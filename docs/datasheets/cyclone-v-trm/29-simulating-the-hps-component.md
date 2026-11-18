<!-- source: cv_5v4.pdf | pdf pages 3448-3467 | printed pages 30-1 to 30-20 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 30. Simulating the HPS Component

<!-- no printed page (pdf 3448) -->
        2020.02.28
                                                                             Simulating the HPS Component
                                                                                                                                                                         30
       cv_5v4                       Subscribe                 Send Feedback


                This section describes the simulation support for the hard processor system (HPS) component. The HPS
                simulation models provide bus functional models of the HPS and FPGA fabric and a simulation model of
                the interface to SDRAM memory.
                The HPS simulation support does not include modules implemented in the HPS, such as the Arm
                Cortex-A9 MPCore processor.
                The simulation support files are specified when the HPS component is instantiated in the Platform
                Designer (Standard) system integration tool. When you enable a particular HPS-FPGA interface, Platform
                Designer (Standard) provides the corresponding model during the generation process.
                The HPS simulation support enables you to develop and verify your own FPGA user logic or intellectual
                property (IP) that interfaces to the HPS component.
                The simulation model supports the following interfaces:
                • Clock and reset interfaces
                • FPGA-to-HPS Advanced Microcontroller Bus Architecture (AMBA) Advanced eXtensible Interface
                  (AXI) slave interface
                • HPS-to-FPGA AXI master interface
                • Lightweight HPS-to-FPGA AXI master interface
                • FPGA-to-HPS SDRAM interface
                • Microprocessor unit (MPU) general-purpose I/O (GPIO) interface
                • MPU standby and event interface
                • Interrupts interface
                • Direct memory access (DMA) controller peripheral request interface
                • Debug Advanced Peripheral Bus (APB) interface
                • System Trace Macrocell (STM) hardware event
                • FPGA cross trigger interface (CTI)
                • FPGA trace port interface unit (TPIU)
                • Boot from FPGA interface
                • Input-only general purpose interface




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.30-2 (pdf 3449) -->
                                                                                                                           cv_5v4
    30-2       Simulation Flows                                                                                         2020.02.28

      Figure 30-1: HPS BFM Block Diagram


                                  Hard Processor System
                                                                                          AXI Protocol Master
                                                                                            IP Components

                                      AXI HPS Master BFM

                                                                                          AXI Protocol Slave
                                                                        Platform           IP Components
                                                                        Designer
                                       AXI HPS Slave BFM
                                                                       (Standard)
                                                                      Interconnect


                                      SDRAM Memory Model
                                                                                               Avalon-MM
                                        Interrupt Sink BFM                                  IP Components


                                           Conduit BFM




               The HPS BFMs use standard function calls from the BFM application programming interface (API), as
               detailed in the remainder of this chapter.
               HPS simulation supports only Verilog HDL or SystemVerilog simulation environments. Users with VHDL
               Custom IP can run BFM simulations so long as a mixed-language simulation license is available on their
               chosen simulator.
               Related Information
               •     Simulation Flows on page 30-2
               •     Instantiating the HPS Component on page 28-1
               •     Avalon Verification IP Suite User Guide
               •     Mentor Verification IP Edition AMBA AXI3TM/AXI4TM User Guide


      Simulation Flows
               Intel provides a functional register transfer level (RTL) simulation and a post–fitter gate–level simulation
               flow. Both simulation flows involve the following major steps, which is defined in the following sections:
               1. Setting up the HPS component for simulation.
               2. Generating the HPS simulation model in Platform Designer (Standard).
               3. Running the simulation.

               Related Information
               Simulating Altera FPGA Designs
               For general information about simulation, refer to the Simulating Altera FPGA Designs chapter in volume
               3 of the Quartus Prime Standard Edition Handbook.



Altera Corporation                                                                                Simulating the HPS Component

                                                                                                                Send Feedback
<!-- p.30-3 (pdf 3450) -->
cv_5v4
2020.02.28                                                            Setting Up the HPS Component for Simulation      30-3

      Setting Up the HPS Component for Simulation
                The following steps outline how to set up the HPS component for simulation.
                1. Add the HPS component from the Platform Designer (Standard) Component Library.
                2. Configure the component based on your application needs by selecting or deselecting the HPS-FPGA
                   interfaces.
                3. Connect the appropriate HPS interfaces to other components in the system. For example, connect the
                   FPGA-to-HPS AXI slave interface to an AXI or Avalon-MM master interface in another component in
                   the system.
                When you create your component, make sure the conduit interfaces have the correct role names and
                widths. Also make sure the conduit interfaces are opposite in direction to what is shown in the HPS
                Conduit Interfaces table.
                Related Information
                Instantiating the HPS Component on page 28-1

      HPS Conduit Interfaces Connecting to the FPGA
                The following tables define the HPS Conduit interfaces that connect to the FPGA.

      Table 30-1: h2f_warm_reset_handshake

                         Role Name                        Direction                             Width

             h2f_pending_rst_req_n                Output                  1

             f2h_pending_rst_ack_n                Input                   1


      Table 30-2: h2f_gp
                  Role Name                         Direction                                   Width
             h2f_gp_in                   Input                            32
             h2f_gp_out                  Output                           32


      Table 30-3: h2f_mpu_events
                  Role Name                         Direction                                   Width
             h2f_mpu_eventi              Input                            1
             h2f_mpu_evento              Output                           1
             h2f_mpu_standbywfe          Output                           2
             h2f_mpu_standbywfi          Output                           2




 Simulating the HPS Component                                                                                Altera Corporation

         Send Feedback
<!-- p.30-4 (pdf 3451) -->
                                                                                              cv_5v4
    30-4       HPS Conduit Interfaces Connecting to the FPGA                               2020.02.28

      Table 30-4: f2h_dma0 to f2h_dma7
                     Role Name                       Direction        Width
           f2h_dma_req<0-7>_req           Input                  1
           f2h_dma_req<0-7>_              Input                  1
           single

           f2h_dma_req<0-7>_ack           Output                 1


      Table 30-5: h2f_debug_apb_sideband
                     Role Name                       Direction        Width
           h2f_dbg_apb_PCLKEN             Input                  1
           h2f_dbg_apb_DBG_APB_           Input                  1
           DISABLE


      Table 30-6: f2h_stm_hw_events
                     Role Name                       Direction        Width
           f2h_stm_hwevents               Input                  28


      Table 30-7: h2f_cti
                     Role Name                       Direction        Width
           h2f_cti_trig_in                Input                  8
           h2f_cti_trig_in_ack            Output                 8
           h2f_cti_trig_out               Output                 8
           h2f_cti_trig_out_ack           Input                  8
           h2f_cti_fpga_clk_en            Input                  1


      Table 30-8: h2f_tpiu
                     Role Name                       Direction        Width
           h2f_tpiu_clk_ctrl              Input                  1
           h2f_tpiu_data                  Output                 32


      Table 30-9: f2h_boot_from_fpga
                     Role Name                       Direction        Width
           f2h_boot_from_fpga_            Input                  1
           ready

           f2h_boot_from_fpga_on_         Input                  1
           failure




Altera Corporation                                                    Simulating the HPS Component

                                                                                  Send Feedback
<!-- p.30-5 (pdf 3452) -->
cv_5v4
2020.02.28                                                             Setting Up the HPS Component for Simulation      30-5

               Setting Up the HPS Component for Simulation
                  The following steps outline how to set up the HPS component for simulation.
                  1. Add the HPS component from the Platform Designer (Standard) Component Library.
                  2. Configure the component based on your application needs by selecting or deselecting the HPS-FPGA
                     interfaces.
                  3. Connect the appropriate HPS interfaces to other components in the system. For example, connect the
                     FPGA-to-HPS AXI slave interface to an AXI or Avalon-MM master interface in another component in
                     the system.
                  When you create your component, make sure the conduit interfaces have the correct role names and
                  widths. Also make sure the conduit interfaces are opposite in direction to what is shown in the HPS
                  Conduit Interfaces table.
                  Related Information
                  Instantiating the HPS Component on page 28-1

      Generating the HPS Simulation Model in Platform Designer (Standard)
                  The following steps outline how to generate the simulation model:
                  1. In Platform Designer (Standard), click Generate HDL under the Generate menu.
                  2. Choose between RTL and post–fit simulation
                     For RTL simulation, perform the following steps:
                     a. Set Create simulation model to Verilog.
                     b. Click Generate.(67)
                     For post–fit simulation, perform the following steps:
                     a. Turn on the Create HDL design files for synthesis option.
                     b. Turn on the Create block symbol file (.bsf) option.(68)(69)
                  3. Click Generate.

                  Related Information
                  • Instantiating the HPS Component on page 28-1
                  • Creating a System with Platform Designer (Standard)
                    For more information about Platform Designer (Standard) simulation, refer to “Simulating a Platform
                    Designer (Standard) System” in the Creating a System with Platform Designer (Standard) chapter in
                    volume 1 of the Quartus Prime Handbook.

      Running the Simulations
                  The steps to run a simulation depend on whether you are running an RTL simulation or a post-fit
                  simulation.




        (67)
             VHDL is supported for HPS simulation and it requires a mix language simulator. However, the BFMs always
             need to be in verilog. Custom components can be in VHDL.
        (68)
             A .bsf file is only needed for schematic entry.
        (69)
             This is not a requirement for simulation or implementation unless a schematic is used.

 Simulating the HPS Component                                                                                 Altera Corporation

          Send Feedback
<!-- p.30-6 (pdf 3453) -->
                                                                                                                        cv_5v4
    30-6       Running HPS RTL Simulation                                                                            2020.02.28

      Running HPS RTL Simulation
               Platform Designer (Standard) generates scripts for several simulators that you can use to complete the
               simulation process, as listed in the following table.

      Table 30-10: Platform Designer (Standard)-Generated Scripts for Supported Simulators

                     Simulator              Script Name                             Directory

           Mentor Graphics*               msim_           <project directory>/<design name>/simulation/mentor
           ModelSim                       setup.tcl

           Cadence NC-Sim                 ncsim_          <project directory>/<design name>/simulation/cadence
                                          setup.sh

           Synopsys VCS                   vcs_setup.sh    <project directory>/<design name>/simulation/synopsys/
                                                          vcs

           Synopsyss VCS-MX               vcsmx_          <project directory>/<design name>/simulation/synopsys/
                                          setup.sh        vcsmx

           Aldec* RivieraPro™             rivierapro_     <project directory>/<design name>/simulation/aldec
                                          setup.tcl


               Related Information
               • Avalon Verification IP Suite User Guide
               • Mentor Verification IP Edition AMBA AXI3TM/AXI4TM User Guide

      Running HPS Post-Fit Simulation
               To run HPS post-fit simulation after successful Platform Designer (Standard) generation, perform the
               following steps:
               1. Add the generated synthesis file set to your Intel Quartus Prime project by performing the following
                  steps:
                  a. In the Quartus Prime software, click Settings in the Assignments menu.
                  b. In the Settings <your system name> dialog box, on the Files tab, browse to <your project directory>/
                     <your system name>/synthesis/ and select <your system name>.qip.
                  c. Click Open. The Select File dialog box closes.
                  d. Click OK. The Settings dialog box closes.
               2. Optionally instantiate your HPS system as the top-level entity in your Intel Quartus Prime project.
               3. Compile the design by clicking Start Compilation in the Processing menu.
               4. Change the EDA Netlist Writer settings, if necessary, by performing the following steps:
                     a. Click Settings in the Assignment menu.
                     b. On the Simulation tab, under the EDA Tool Settings tab, you can specify the following EDA Netlist
                        Writer settings:




Altera Corporation                                                                              Simulating the HPS Component

                                                                                                            Send Feedback
<!-- p.30-7 (pdf 3454) -->
cv_5v4
2020.02.28                                                                                 Post-Fit Simulation Files     30-7

                       • Tool name—The name of the simulation tool
                       • Format for output netlist
                       • Output directory
                   c. Click OK.
                5. To create the post-fitter simulation model with Quartus Prime EDA Netlist Writer, perform the
                   following steps:
                    a. Click Start in the Processing menu.
                    b. Click Start EDA Netlist Writer.
                Related Information
                Quartus Prime Help

             Post-Fit Simulation Files
                Post-fit simulation is the simulation of the netlist generated from the original RTL design after it has been
                mapped, synthesized, and fit. The netlist represents the actual hardware and its connections as they appear
                in the FPGA. Quartus Prime generates the netlist and can generate a Standard Delay Format (.sdf) file
                with the timing information for all connections. The simulation can be functional only (without the
                timing information) where all wires and gates take zero time, or it can be a timing simulation where the
                time for all transitions is based on the SDF information.
                Post-fit simulation can serve a number of different purposes. It can be used to perform a dynamic verifica‐
                tion of the timing of the design, or it can be used to verify the functional correctness of either the design,
                the compilation flow (in particular, the fitter), or both.
                This table uses the following symbols:
                •   <ACDS install> = Intel SoC FPGA Embedded Development Suite installation path
                •   <Avalon Verification IP> = <ACDS install>/ip/altera/sopc_builder_ip/verification
                •   <AXI Verification IP> = <ACDS install>/ip/altera/mentor_vip_ae
                •   <HPS Post-fit Sim> = <ACDS install>/ip/altera/hps/postfitter_simulation
                •   <Device Sim Lib> = <ACDS install>/quartus/eda/sim_lib

      Table 30-11: Post-Fit Simulation Files

               Library                         Directory                                            File

             Altera          <Avalon Verification IP>/lib/                    verbosity_pkg.sv
             Verification IP
                                                                              avalon_mm_pkg.sv
             Library
                                                                              avalon_utilities_pkg.sv

             Avalon Clock   <Avalon Verification IP>/altera_                  altera_avalon_clock_source.sv
             Source BFM     avalon_clock_source/

             Avalon Reset   <Avalon Verification IP>/altera_                  altera_avalon_reset_source.sv
             Source BFM     avalon_reset_source/

             Avalon MM      <Avalon Verification IP>/altera_                  altera_avalon_mm_slave_bfm.sv
             Slave BFM      avalon_mm_slave_bfm/




 Simulating the HPS Component                                                                                  Altera Corporation

         Send Feedback
<!-- p.30-8 (pdf 3455) -->
                                                                                                              cv_5v4
    30-8          Post-Fit Simulation Files                                                                2020.02.28

                Library                          Directory                              File

              Avalon         <Avalon Verification IP>/altera_       altera_avalon_interrupt_sink.sv
              Interrupt Sink avalon_interrupt_sink/
              BFM

              Mentor AXI      <AXI Verification IP>/common/         questa_mvc_svapi.svh
              Verification IP
              Library

              Mentor AXI3       <AXI Verification IP>/axi3/axi3/    mgc_common_axi.sv
              BFM               bfm/
                                                                    mgc_axi_master.sv
                                                                    mgc_axi_slave.sv

              HPS Post-Fit      <HPS Post-fit Sim>/                 All the files in the directory
              Simulation
              Library

              Device            <Device Sim Lib>/                   altera_primitives.v
              Simulation
                                                                    220model.v
              Library(70)
                                                                    sgate.v
                                                                    altera_mf.v
                                                                    altera_lnsim.sv
                                                                    cyclonev_atoms.v
                                                                    arriav_atoms.v
                                                                    mentor/cyclonev_atoms_ncrypt.v
                                                                    mentor/arriav_atoms_ncrypt.v

              EDA Netlist       <User project directory>/           *.vo
              Writer
                                                                    *.vho
              Generated
              Post-Fit                                              (Mixed-language simulator is needed for
              Simulation                                            Verilog HDL and VHDL mixed design)
              Model

              User testbench <User project directory>/              *.v
              files
                                                                    *.sv
                                                                    *.vhd
                                                                    (Mixed-language simulator is needed for
                                                                    Verilog HDL and VHDL mixed design)




       (70)
               The device simulation library is not needed with .


Altera Corporation                                                                    Simulating the HPS Component

                                                                                                  Send Feedback
<!-- p.30-9 (pdf 3456) -->
cv_5v4
2020.02.28                                                                             BFM API Hierarchy Format      30-9

             BFM API Hierarchy Format
                For post-fit simulation, you must call the BFM API in your test program with a specific hierarchy. The
                hierarchy format is:
                <DUT>.\<HPS>|fpga_interfaces|<interface><space>.<BFM>.<API function>

                Where:
                • <DUT> is the instance name of the design under test that you instantiated in your test bench . The
                  design under test is the HPS component.
                • <HPS> is the HPS component instance name that you use in your Platform Designer (Standard)
                  system.
                • <interface> is the instance name of a specific FPGA-to-HPS or HPS-to-FPGA interface. This name can
                  be found in the fpga_interfaces.sv file located in <project directory>/<design name>/synthesis/
                  submodules.
                • <space>—You must insert one space character after the interface instance name.
                • <BFM> is the BFM instance name. To identify the BFM instance name, in <ACDS install>/ip/
                  altera/hps/postfitter_simulation, find the SystemVerilog file corresponding to the interface type that
                  you are using. This SystemVerilog file contains the BFM instance name.
                For example, a path for the Lightweight HPS-to-FPGA master interface hierarchy could be formed as
                follows:
                top.dut.\my_hps_component|fpga_interface|hps2fpga_light_weight .h2f_lw_axi_master

                Notice the space after hps2fpga_light_weight. Omitting this space would cause simulation failure
                because the instance name hps2fpga_light_weight , including the space, is the name used in the post-fit
                simulation model generated by the Intel Quartus Prime software.


      Clock and Reset Interfaces
      Clock Interface
                Platform Designer (Standard) generates the BFM clock for each clock input interface from the FPGA
                component. For the FPGA-to-HPS PLL reference clocks, specify the BFM reference clock frequency in the
                Reference clock frequency field in the HPS Clocks page when instantiating the HPS component in
                Platform Designer (Standard).

      Table 30-12: HPS Clock Input Interface Simulation Model
                The Intel clock source BFM application programming interface (API) applies to all the BFMs listed in this
                table. Your Verilog interfaces use the same API.
                            Interface Name                                          BFM Instance Name

             f2h_periph_ref_clock                                 f2h_periph_ref_clock_inst

             f2h_sdram_ref_clock                                  f2h_sdram_ref_clock_inst


                Platform Designer (Standard) generates the clock source BFM for each clock output interface from the
                HPS component. For HPS-to-FPGA user clocks, specify the BFM clock rate in the User clock frequency
                field in the HPS Clocks page when instantiating the HPS component in Platform Designer (Standard).



 Simulating the HPS Component                                                                              Altera Corporation

         Send Feedback
<!-- p.30-10 (pdf 3457) -->
                                                                                                                            cv_5v4
    30-10      Reset Interface                                                                                           2020.02.28

               The HPS-to-FPGA TPIU generates a clock output to the FPGA, named h2f_tpiu_clock. In simulation,
               the clock source BFM also represents this clock output’s behavior. Also, the HPS-to-FPGA debug APB
               interface generates a clock output to the FPGA, named h2f_debug_apb_clock.

      Table 30-13: HPS Clock Output Interface Simulation Model
               The Intel clock source BFM application programming interface (API) applies to all the BFMs listed in this
               table. Your Verilog interfaces use the same API.
                             Interface Name                                          BFM Instance Name

            h2f_user0_clock                                       h2f_user0_clock_inst

            h2f_user1_clock                                       h2f_user1_clock_inst

            h2f_user2_clock                                       h2f_user2_clock_inst

            h2f_tpiu_clock                                        h2f_tpiu_clock_inst


               Related Information
               Memory-Mapped Interfaces on page 29-1

      Reset Interface
               The HPS reset request and handshake interfaces are connected to conduit BFMs for simulation.

      Table 30-14: HPS Reset Input Interface Simulation Model
               You can monitor the reset request interface state changes or set the interface by using the API listed.
                     Interface Name                    BFM Instance Name                    API Function Names

            f2h_cold_reset_req                     f2h_cold_reset_req_           get_f2h_cold_rst_req_n()
                                                   inst

            f2h_debug_reset_req                    f2h_debug_reset_req_          get_f2h_dbg_rst_req_n()
                                                   inst

            f2h_warm_reset_req                     f2h_warm_reset_req_           get_f2h_warm_rst_req_n()
                                                   inst

            h2f_warm_reset_handshake               h2f_warm_reset_               set_h2f_pending_rst_req_n()
                                                   handshake_inst
                                                                                 get_f2h_pending_rst_ack_n()



      Table 30-15: HPS Reset Output Interface Simulation Model
               The reset source BFM application programming interface applies to all the BFMs listed.
                             Interface Name                                          BFM Instance Name

            h2f_reset                                             h2f_reset_inst

            h2f_cold_reset                                        h2f_cold_reset_inst

            h2f_debug_apb_reset                                   h2f_debug_apb_reset_inst




Altera Corporation                                                                              Simulating the HPS Component

                                                                                                             Send Feedback
<!-- p.30-11 (pdf 3458) -->
cv_5v4
2020.02.28                                                                         FPGA-to-HPS AXI Slave Interface     30-11

      Table 30-16: Configuration of Reset Source BFM for HPS Reset Output Interface
                 The HPS reset output interface is connected to a reset source BFM. Platform Designer (Standard)
                 configures the BFM as shown in the following table. The parameter value of the instantiated BFM is
                 configured for HPS simulation.
                  Parameter                   BFM Value                                    Meaning

             Assert reset high         Off                        This parameter is off, specifying an active-low reset
                                                                  signal from the BFM.

             Cycles of initial reset   0                          This parameter is 0, specifying that the BFM does
                                                                  not assert the reset signal automatically.


                 Related Information
                 • Memory-Mapped Interfaces on page 29-1
                 • Avalon Verification IP Suite User Guide


      FPGA-to-HPS AXI Slave Interface
                 The FPGA-to-HPS AXI slave interface, f2h_axi_slave, is connected to a Mentor Graphics AXI slave
                 BFM for simulation with an instance name of f2h_axi_slave_inst. Platform Designer (Standard)
                 configures the BFM as shown in the following table. The BFM clock input is connected to f2h_axi_clock
                 clock.

      Table 30-17: Configuration of FPGA-to-HPS AXI Slave BFM

                                  Parameter                                                  Value

             AXI Address Width                                    32

             AXI Read Data Width                                  32, 64, or 128

             AXI Write Data Width                                 32, 64, or 128

             AXI ID Width                                         8


                 You control and monitor the AXI slave BFM by using the BFM API.
                 Related Information
                 • Memory-Mapped Interfaces on page 29-1
                 • Mentor Verification IP Edition AMBA AXI3/AXI4 User Guide
                   The Mentor Verification IP User guide provides details of the API and connection guidelines for the
                   AXI3 and AXI4 BFMs.




 Simulating the HPS Component                                                                                 Altera Corporation

         Send Feedback
<!-- p.30-12 (pdf 3459) -->
                                                                                                                    cv_5v4
    30-12      HPS-to-FPGA AXI Master Interface                                                                  2020.02.28



      HPS-to-FPGA AXI Master Interface
               The HPS-to-FPGA AXI master interface, h2f_axi_master, is connected to a Mentor Graphics AXI master
               BFM for simulation with an instance name of h2f_axi_master_inst. In Platform Designer (Standard),
               you can configure the HPS-to-FPGA interface with the following address, data, and ID widths. The BFM
               clock input is connected to h2f_axi_clock clock.

      Table 30-18: Configuration of HPS-to-FPGA AXI Master BFM

                               Parameter                                                Value

            AXI Address Width                                   30

            AXI Read and Write Data Width                       32, 64, or 128

            AXI ID Width                                        12


               You control and monitor the AXI master BFM by using the BFM API.
               Related Information
               • Memory-Mapped Interfaces on page 29-1
               • Mentor Verification IP Edition AMBA AXI3/AXI4 User Guide
                 The Mentor Verification IP User guide provides details of the API and connection guidelines for the
                 AXI3 and AXI4 BFMs.


      Lightweight HPS-to-FPGA AXI Master Interface
               The lightweight HPS-to-FPGA AXI master interface, h2f_lw_axi_master, is connected to a Mentor
               Graphics AXI master BFM for simulation with an instance name of h2f_lw_axi_master_inst. Platform
               Designer (Standard) configures the BFM as shown in the following table. The BFM clock input is
               connected to h2f_lw_axi_clock clock.

      Table 30-19: Configuration of Lightweight HPS-to-FPGA AXI Master BFM

                               Parameter                                                Value

            AXI Address Width                                   21

            AXI Read and Write Data Width                       32

            AXI ID Width                                        12


               You control and monitor the AXI master BFM by using the BFM API.
               Related Information
               • Memory-Mapped Interfaces on page 29-1


Altera Corporation                                                                          Simulating the HPS Component

                                                                                                        Send Feedback
<!-- p.30-13 (pdf 3460) -->
cv_5v4
2020.02.28                                                                        FPGA-to-HPS SDRAM Interface     30-13

              • Mentor Verification IP Edition AMBA AXI3/AXI4 User Guide
                The Mentor Verification IP User guide provides details of the API and connection guidelines for the
                AXI3 and AXI4 BFMs.


      FPGA-to-HPS SDRAM Interface
              The HPS component contains a memory interface simulation model to which all of the FPGA-to-HPS
              SDRAM interfaces are connected. The model is based on the HPS implementation and provides cycle-level
              accuracy, reflecting the true bandwidth and latency of the interface. However, the model does not have the
              detailed configuration provided by the HPS software, and hence does not reflect any inter-port scheduling
              that might occur under contention on the real hardware when different priorities or weights are used.

              Related Information
              Functional Description—Hard Memory Interface
              For more information, refer to “EMI-Related HPS Features in SoC Devices” in the Functional Description
              —Hard Memory Interface chapter in volume 3 of the External Memory Interface Handbook.

      HPS Memory Interface Simulation
              The HPS component provides a complete simulation model of the HPS memory interface controller and
              PHY, with cycle-level accuracy, comparable to the simulation models for the FPGA memory interface.
              There are three simulation modes:
              • Skip-cal - In the simulation, the memory comes up already calibrated.
              • Quick-cal - The calibration process is sped up so that you do not have to wait so long into the
                simulation to start reading or writing memory.
              • Full-cal - The entire calibration sequence is simulated. This means that you will be waiting a while
                before the memory controller is online.
              The simulation model supports only the skip-cal simulation mode. Quick-cal and full-cal are not
              supported. Although an example design is not provided, you can create a test design by adding the traffic
              generator component to your design using Platform Designer (Standard). Also, the HPS simulation model
              does not use external memory pins to connect to the DDR memory model; instead, the memory model is
              incorporated directly into the HPS SDRAM interface simulation modules.
              One of the various ways you can simulate the FPGA-to-SDRAM interfaces is by:
              • Bring the interfaces out of reset; otherwise, transactions cannot occur.
              • Connect the H2F reset to the F2H port resets.
              • Add a stage to your testbench to assert and deassert the H2F reset in the HPS.
              The appropriate Verilog code is shown below:

               Initial
               begin
                  // Assert reset
               <base name>.hps.fpga_interfaces.h2f_reset_inst.reset_assert();
                  // Delay
                  #1
                  // Deassert reset
               <base name>.hps.fpga_interfaces.h2f_reset_inst.reset_deassert();
               end



 Simulating the HPS Component                                                                            Altera Corporation

         Send Feedback
<!-- p.30-14 (pdf 3461) -->
                                                                                                                   cv_5v4
    30-14      HPS-to-FPGA MPU Event Interface                                                                  2020.02.28



      HPS-to-FPGA MPU Event Interface
               The HPS-to-FPGA MPU event interface is connected to a conduit BFM for simulation. The following table
               lists the name of each interface, along with API function names for each type of simulation. You can
               monitor the interface state changes or set the interface by using the API listed.

      Table 30-20: HPS-to-FPGA MPU Event Interface Simulation Model
               The usage of conduit get_*() and set_*() API functions is the same as with the general Avalon conduit
               BFM.
        Interface Name      BFM Instance Name      RTL Simulation API Function Post‑Fit Simulation API Function Names
                                                             Names

            h2f_mpu_      h2f_mpu_events_inst     get_h2f_mpu_eventi()          get_eventi()
            events
                                                                                set_evento()
                                                  set_h2f_mpu_evento()          set_standbywfe()
                                                                                set_standbywfi()
                                                  set_h2f_mpu_
                                                  standbywfe()

                                                  set_h2f_mpu_
                                                  standbywfi()



               Related Information
               Avalon Verification IP Suite User Guide


      Interrupts Interface
               The FPGA-to-HPS interrupts interface is connected to an Avalon interrupt sink BFM for simulation.

      Table 30-21: FPGA-to-HPS Interrupts Interface Simulation Model

                            Interface Name                                      BFM Instance Name

            f2h_irq0                                           f2h_irq0_inst

            f2h_irq1                                           f2h_irq1_inst



               The HPS-to-FPGA peripheral interfaces are connected to conduit BFMs for simulation. When you enable
               the peripheral interrupt, the corresponding peripheral signal to the FPGA is exposed.

      Table 30-22: HPS-to-FPGA Peripherals Interrupt Interface Simulation Model
                       Interface Name                                      BFM Instance Name
            h2f_can0_interrupt                      h2f_can0_interrupt_inst

            h2f_can1_interrupt                      h2f_can1_interrupt_inst

            h2f_clkmgr_interrupt                    h2f_clkmgr_interrupt_inst



Altera Corporation                                                                         Simulating the HPS Component

                                                                                                       Send Feedback
<!-- p.30-15 (pdf 3462) -->
cv_5v4
2020.02.28                                                            Interrupts Interface    30-15

                      Interface Name                      BFM Instance Name
             h2f_mpuwakeup_interrupt   h2f_mpuwakeup_interrupt_inst

             h2f_cti_interrupt0        h2f_cti_interrupt0_inst

             h2f_cti_interrupt1        h2f_cti_interrupt1_inst

             h2f_dma_interrupt0        h2f_dma_interrupt0_inst

             h2f_dma_interrupt1        h2f_dma_interrupt1_inst

             h2f_dma_interrupt2        h2f_dma_interrupt2_inst

             h2f_dma_interrupt3        h2f_dma_interrupt3_inst

             h2f_dma_interrupt4        h2f_dma_interrupt4_inst

             h2f_dma_interrupt5        h2f_dma_interrupt5_inst

             h2f_dma_interrupt6        h2f_dma_interrupt6_inst

             h2f_dma_interrupt7        h2f_dma_interrupt7_inst

             h2f_dma_abort_interrupt   h2f_dma_abort_interrupt_inst

             h2f_emac0_interrupt       h2f_emac0_interrupt_inst

             h2f_emac1_interrupt       h2f_emac1_interrupt_inst

             h2f_fpga_man_interrupt    h2f_fpga_man_interrupt_inst

             h2f_gpio0_interrupt       h2f_gpio0_interrupt_inst

             h2f_gpio1_interrupt       h2f_gpio1_interrupt_inst

             h2f_gpio2_interrupt       h2f_gpio2_interrupt_inst

             h2f_i2c_emac0_interrupt   h2f_i2c_emac0_interrupt_inst

             h2f_i2c_emac1_interrupt   h2f_i2c_emac1_interrupt_inst

             h2f_i2c0_interrupt        h2f_i2c0_interrupt_inst

             h2f_i2c1_interrupt        h2f_i2c1_interrupt_inst

             h2f_l4sp0_interrupt       h2f_l4sp0_interrupt_inst

             h2f_l4sp1_interrupt       h2f_l4sp1_interrupt_inst

             h2f_nand_interrupt        h2f_nand_interrupt_inst

             h2f_osc0_interrupt        h2f_osc0_interrupt_inst

             h2f_osc1_interrupt        h2f_osc1_interrupt_inst

             h2f_qspi_interrupt        h2f_qspi_interrupt_inst

             h2f_sdmmc_interrupt       h2f_sdmmc_interrupt_inst

             h2f_spi0_interrupt        h2f_spi0_interrupt_inst

             h2f_spi1_interrupt        h2f_spi1_interrupt_inst

             h2f_spi2_interrupt        h2f_spi2_interrupt_inst

             h2f_spi3_interrupt        h2f_spi3_interrupt_inst

             h2f_usb0_interrupt        h2f_usb0_interrupt_inst


 Simulating the HPS Component                                                        Altera Corporation

         Send Feedback
<!-- p.30-16 (pdf 3463) -->
                                                                                                                       cv_5v4
    30-16      HPS-to-FPGA Debug APB Interface                                                                      2020.02.28

                      Interface Name                                          BFM Instance Name
            h2f_usb1_interrupt                       h2f_usb1_interrupt_inst

            h2f_wdog0_interrupt                      h2f_wdog0_interrupt_inst

            h2f_wdog1_interrupt                      h2f_wdog1_interrupt_inst

            h2f_uart0_interrupt                      h2f_uart0_interrupt_inst

            h2f_uart1_interrupt                      h2f_uart1_interrupt_inst




      HPS-to-FPGA Debug APB Interface
               The HPS-to-FPGA debug APB interface is connected to an Intel conduit BFM for simulation. The
               following table lists the name of each interface, along with API function names for each type of simulation.
               You can monitor the interface state changes or set the interface by using the API functions listed.

      Table 30-23: HPS-to-FPGA Debug APB Interface Simulation Model

            Interface Name           BFM Name           RTL Simulation API Function      Post-Fit Simulation API Function
                                                                  Names                               Names

            h2f_debug_apb      h2f_debug_apb           set_h2f_dbg_apb_PADDR()           set_PADDR()
                                                                                         set_PADDR_31()
                                                       set_h2f_dbg_apb_PADDR_            set_PENABLE()
                                                       31()                              get_PRDATA()
                                                                                         get_PREADY()
                                                       set_h2f_dbg_apb_                  set_PSEL()
                                                       PENABLE()                         get_PSLVERR()
                                                                                         set_PWDATA()
                                                       get_h2f_dbg_apb_PRDATA()          set_PWRITE()

                                                       get_h2f_dbg_apb_PREADY()

                                                       set_h2f_dbg_apb_PSEL()

                                                       get_h2f_dbg_apb_
                                                       PSLVERR()

                                                       set_h2f_dbg_apb_PWDATA()

                                                       set_h2f_dbg_apb_PWRITE()

            h2f_debug_apb_     h2f_debug_apb_          get_h2f_dbg_apb_PCLKEN()          get_PCLKEN()
            sideband           sideband                                                  get_DBG_APB_DISABLE()
                                                       get_h2f_dbg_apb_DBG_APB_
                                                       DISABLE()




      FPGA-to-HPS System Trace Macrocell Hardware Event Interface
               The FPGA-to-HPS STM hardware event interface is connected to a conduit BFM for simulation. The
               following table lists the name of each interface, along with the API function name for each type of
               simulation. You can monitor the interface state changes or set the interface by using the API functions
               listed.


Altera Corporation                                                                            Simulating the HPS Component

                                                                                                           Send Feedback
<!-- p.30-17 (pdf 3464) -->
cv_5v4
2020.02.28                                                                    HPS-to-FPGA Cross-Trigger Interface     30-17

      Table 30-24: FPGA-to-HPS STM Hardware Event Interface Simulation Model

               Interface Name                BFM Name                 RTL Simulation API          Post‑Fit Simulation API
                                                                       Function Name                 Function Name

             f2h_stm_hw_events       f2h_stm_hw_events_inst get_f2h_stm_hwevents() get_stm_events()




      HPS-to-FPGA Cross-Trigger Interface
                The HPS-to-FPGA cross-trigger interface is connected to a conduit BFM for simulation. The following
                table lists the name of each interface, along with API function names for each type of simulation. You can
                monitor the interface state changes or set the interface by using the API functions listed.

      Table 30-25: HPS-to-FPGA Cross-Trigger Interface Simulation Model

        Interface Name          BFM Name     RTL Simulation API Function Names Post‑Fit Simulation API Function Names

                                             get_h2f_cti_trig_in()                get_trig_in()


                                             set_h2f_cti_trig_in_ack()            set_trig_inack()


             h2f_cti       h2f_cti_inst      set_h2f_cti_trig_out()               set_trig_out()


                                             get_h2f_cti_trig_out_ack()           get_trig_outack()


                                             get_h2f_cti_fpga_clk_en()            get_clk_en()




      HPS-to-FPGA Trace Port Interface
                The HPS-to-FPGA trace port interface is connected to a conduit BFM for simulation. The following table
                lists the name of each interface, along with API function names for each type of simulation. You can
                monitor the interface state changes or set the interface by using the API functions listed.

      Table 30-26: HPS-to-FPGA Trace Port Interface Simulation Model

               Interface Name                BFM Name                 RTL Simulation API          Post-Fit Simulation API
                                                                       Function Names                Function Names

                                                                  get_h2f_tpiu_clk_ctl() get_traceclk_ctl()
             h2f_tpiu                h2f_tpiu_inst
                                                                  set_h2f_tpiu_data()          set_trace_data()




 Simulating the HPS Component                                                                                Altera Corporation

         Send Feedback
<!-- p.30-18 (pdf 3465) -->
                                                                                                                      cv_5v4
    30-18      FPGA-to-HPS DMA Handshake Interface                                                                 2020.02.28



      FPGA-to-HPS DMA Handshake Interface
               The FPGA-to-HPS DMA handshake interface is connected to a conduit BFM for simulation. The following
               table lists the name for each interface, along with API function names for each type of simulation. You can
               monitor the interface state changes or set the interface by using the API listed.

      Table 30-27: FPGA-to-HPS DMA Handshake Interface Simulation Model
               The usage of conduit get_*() and set_*() API functions is the same as with the general Avalon conduit
               BFM.
                Interface Name             BFM Instance Name      RTL Simulation API    Post‑Fit Simulation API Function
                                                                   Function Names                    Names

            f2h_dma0                      f2h_dma0_inst          get_f2h_dma0_           get_channel0_req()
                                                                 req()                   get_channel0_single()
                                                                                         set_channel0_xx_ack()
                                                                 get_f2h_dma0_
                                                                 single()

                                                                 set_f2h_dma0_
                                                                 ack()

            f2h_dma1                      f2h_dma1_inst          get_f2h_dma1_           get_channel1_req()
                                                                 req()                   get_channel1_single()
                                                                                         set_channel1_xx_ack()
                                                                 get_f2h_dma1_
                                                                 single()

                                                                 set_f2h_dma1_
                                                                 ack()

            f2h_dma2                      f2h_dma2_inst          get_f2h_dma2_           get_channel2_req()
                                                                 req()                   get_channel2_single()
                                                                                         set_channel2_xx_ack()
                                                                 get_f2h_dma2_
                                                                 single()

                                                                 set_f2h_dma2_
                                                                 ack()

            f2h_dma3                      f2h_dma3_inst          get_f2h_dma3_           get_channel3_req()
                                                                 req()                   get_channel3_single()
                                                                                         set_channel3_xx_ack()
                                                                 get_f2h_dma3_
                                                                 single()

                                                                 set_f2h_dma3_
                                                                 ack()




Altera Corporation                                                                            Simulating the HPS Component

                                                                                                          Send Feedback
<!-- p.30-19 (pdf 3466) -->
cv_5v4
2020.02.28                                                                            Boot from FPGA Interface     30-19


                 Interface Name           BFM Instance Name      RTL Simulation API    Post‑Fit Simulation API Function
                                                                  Function Names                    Names

             f2h_dma4                    f2h_dma4_inst         get_f2h_dma4_            get_channel4_req()
                                                               req()                    get_channel4_single()
                                                                                        set_channel4_xx_ack()
                                                               get_f2h_dma4_
                                                               single()

                                                               set_f2h_dma4_
                                                               ack()

             f2h_dma5                    f2h_dma5_inst         get_f2h_dma5_            get_channel5_req()
                                                               req()                    get_channel5_single()
                                                                                        set_channel5_xx_ack()
                                                               get_f2h_dma5_
                                                               single()

                                                               set_f2h_dma5_
                                                               ack()

             f2h_dma6                    f2h_dma6_inst         get_f2h_dma6_            get_channel6_req()
                                                               req()                    get_channel6_single()
                                                                                        set_channel6_xx_ack()
                                                               get_f2h_dma6_
                                                               single()

                                                               set_f2h_dma6_
                                                               ack()

             f2h_dma7                    f2h_dma7_inst         get_f2h_dma7_            get_channel7_req()
                                                               req()                    get_channel7_single()
                                                                                        set_channel7_xx_ack()
                                                               get_f2h_dma7_
                                                               single()

                                                               set_f2h_dma7_
                                                               ack()



                Related Information
                Avalon Verification IP Suite User Guide


      Boot from FPGA Interface
                The boot from FPGA interface is connected to a conduit BFM for simulation. You can monitor the
                interface state changes or set the interface by using the API functions in the table below.




 Simulating the HPS Component                                                                             Altera Corporation

         Send Feedback
<!-- p.30-20 (pdf 3467) -->
                                                                                                                     cv_5v4
    30-20      General Purpose Input Interface                                                                    2020.02.28

      Table 30-28: Boot from FPGA Interface Simulation Model
                Interface Name                    BFM Name           RTL simulation API Function    Post-fit Simulation
                                                                               Names               API Function Names
            f2h_boot_from_fpga             f2h_boot_from_fpga_       get_f2h_boot_from_            get_boot_fpga_
                                           inst                      fpga_ready()                  ready()

                                                                     get_f2h_boot_from_            get_boot_from_
                                                                     fpga_on_failure()             fpga_on_
                                                                                                   failure()




      General Purpose Input Interface
               The general purpose input (GPI) interface is connected to a conduit BFM for simulation. You can monitor
               the interface state changes or set the interface by using the API functions in the table below.

      Table 30-29: General Purpose Input Interface Simulation Model
                Interface Name                     BFM Name                   RTL simulation API function names
            hps_io                        hps_io_inst                  get_hps_io_gpio_inst_HLGPI0()
                                                                       get_hps_io_gpio_inst_HLGPI1()
                                                                       get_hps_io_gpio_inst_HLGPI2()
                                                                       get_hps_io_gpio_inst_HLGPI3()
                                                                       get_hps_io_gpio_inst_HLGPI4()
                                                                       get_hps_io_gpio_inst_HLGPI5()
                                                                       get_hps_io_gpio_inst_HLGPI6()
                                                                       get_hps_io_gpio_inst_HLGPI7()
                                                                       get_hps_io_gpio_inst_HLGPI8()
                                                                       get_hps_io_gpio_inst_HLGPI9()
                                                                       get_hps_io_gpio_inst_HLGPI10()
                                                                       get_hps_io_gpio_inst_HLGPI11()
                                                                       get_hps_io_gpio_inst_HLGPI12()
                                                                       get_hps_io_gpio_inst_HLGPI13()




Altera Corporation                                                                         Simulating the HPS Component

                                                                                                        Send Feedback
