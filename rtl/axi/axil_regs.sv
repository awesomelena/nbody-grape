module axil_regs
    import nbody_formats_pkg::*;
#(
    parameter logic [31:0] VERSION = 32'h0000_0001,
    parameter int P = 4
) (
    input logic s_axi_aclk,
    input logic s_axi_aresetn,
    // axi4-lite
    input logic [7:0] s_axi_awaddr,
    input logic s_axi_awvalid,
    output logic s_axi_awready,
    input logic [31:0] s_axi_wdata,
    input logic [3:0] s_axi_wstrb,
    input logic s_axi_wvalid,
    output logic s_axi_wready,
    output logic [1:0] s_axi_bresp,
    output logic s_axi_bvalid,
    input logic s_axi_bready,
    input logic [7:0] s_axi_araddr,
    input logic s_axi_arvalid,
    output logic s_axi_arready,
    output logic [31:0] s_axi_rdata,
    output logic [1:0] s_axi_rresp,
    output logic s_axi_rvalid,
    input  logic s_axi_rready,
  
    output logic start_pulse,
    output logic [31:0] n_bodies,
    output logic [31:0] n_act,
    output logic [63:0] t_now,
    output logic [31:0] eps2,
    output logic echo_mode,

    input logic busy,
    input logic done,
    input logic ovf_any,
    input logic [31:0] cycles,
    input logic [31:0] stall_cycles
);
    // offsets
    localparam logic [7:0] R_CTRL = 8'h00, R_STATUS = 8'h04, R_N_BODIES = 8'h08, R_N_ACT = 8'h0C, R_T_NOW_LO = 8'h10, R_T_NOW_HI = 8'h14, R_EPS2 = 8'h18, R_CYCLES = 8'h1C, R_STALL = 8'h20, R_VERSION = 8'h24, R_P = 8'h28, R_FORMAT_ID = 8'h2C;
  
    localparam logic [31:0] FORMAT_ID = {8'(SF_EXP_BITS), 8'(SF_MAN_BITS), 8'(POS_FRAC), 8'(TIME_FRAC)};

    // todo: implemenatation of axi-lite
    assign s_axi_awready = 1'b0;
    assign s_axi_wready = 1'b0;
    assign s_axi_bresp = 2'b00;
    assign s_axi_bvalid = 1'b0;
    assign s_axi_arready = 1'b0;
    assign s_axi_rdata = '0;
    assign s_axi_rresp = 2'b00;
    assign s_axi_rvalid = 1'b0;
    assign start_pulse = 1'b0;
    assign n_bodies = '0;
    assign n_act = '0;
    assign t_now = '0;
    assign eps2 = '0;
    assign echo_mode = 1'b0;
    
endmodule
