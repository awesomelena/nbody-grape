module nbody_top
    import nbody_types_pkg::*;
#(
    parameter int P = 4
) (
    input logic s_axi_aclk,
    input logic s_axi_aresetn,
    input logic core_clk,
    input logic core_rst,
    // axi4-lite
    input  logic [7:0]  s_axi_awaddr,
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
    input logic s_axi_rready,
    // memory of object j
    input logic bram_en,
    input logic [3:0] bram_we,
    input logic [31:0] bram_addr,
    input logic [31:0] bram_din,
    // memory of object i
    input logic s_axis_i_tvalid,
    output logic s_axis_i_tready,
    input logic [63:0] s_axis_i_tdata,
    input logic s_axis_i_tlast,
    // results
    output logic m_axis_r_tvalid,
    input logic m_axis_r_tready,
    output logic [63:0] m_axis_r_tdata,
    output logic m_axis_r_tlast,
    output logic irq_done
);
    // todo: everything
    assign s_axi_awready = 1'b0;
    assign s_axi_wready = 1'b0;
    assign s_axi_bresp = 2'b00;
    assign s_axi_bvalid = 1'b0;
    assign s_axi_arready = 1'b0;
    assign s_axi_rdata = '0;
    assign s_axi_rresp = 2'b00;
    assign s_axi_rvalid = 1'b0;
    assign s_axis_i_tready = 1'b0;
    assign m_axis_r_tvalid = 1'b0;
    assign m_axis_r_tdata = '0;
    assign m_axis_r_tlast = 1'b0;
    assign irq_done = 1'b0;

endmodule
