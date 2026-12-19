module nbody_core
    import nbody_types_pkg::*;
    import nbody_formats_pkg::*;
#(
    parameter int P = 4
) (
    input logic    clk,
    input logic    rst,
    
    input logic start, 
    input id_t n_bodies,
    input id_t n_act,
    input time_t t_now,
    input sf_t eps2,
    output logic busy,
    output logic done,
    output logic [31:0] cycles,
    output logic [31:0] stall_cycles,
    // write in memory j
    input logic wclk,
    input logic j_we,
    input id_t j_waddr,
    input jrec_t j_wdata,
    // write in memory i
    input logic i_valid,
    output logic i_ready,
    input ipart_t i_data,
    // rresults
    output logic r_valid,
    input logic r_ready,
    output result_t r_data
);
    localparam int AW = $clog2(LIMITS_N_MAX);

    // memory of body j
    logic j_re;
    logic [AW-1:0] j_raddr;
    logic [$bits(jrec_t)-1:0] j_rdata;
    mem_sdp #(.W($bits(jrec_t)), .DEPTH(LIMITS_N_MAX)) u_jmem (.wclk(wclk), .we(j_we), .waddr(j_waddr[AW-1:0]), .wdata(j_wdata), .rclk(clk), .re(j_re), .raddr(j_raddr), .rdata(j_rdata));

    // systolic array
    logic jv [P+1];
    jpred_t jb [P+1];
    logic rv [P];
    result_t rr [P];

    // todo...
    assign jv[0] = 1'b0;
    assign jb[0] = '0;

    for (genvar p = 0; p < P; p++) begin : g_chain
        force_chain u_chain (
            .clk(clk), .rst(rst),
            .j_in_valid(jv[p]), .j_in(jb[p]), .j_out_valid(jv[p+1]), .j_out(jb[p+1]),
            .i_load(1'b0 /* TODO */), .i_next('0 /* TODO */),
            .eps2(eps2),
            .res_valid(rv[p]), .res(rr[p]));
    end

    // todo...
    assign j_re = 1'b0;
    assign j_raddr = '0;
    assign busy = 1'b0;
    assign done = 1'b0;
    assign cycles = '0;
    assign stall_cycles = '0;
    assign i_ready = 1'b0;
    assign r_valid = 1'b0;
    assign r_data = '0;

endmodule