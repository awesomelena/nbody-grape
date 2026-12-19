module sf_add
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t a,
    input sf_t b,
    output logic out_valid,
    output sf_t y
);

    // todo: implementation of datapath
    pipe_delay #(.W(1), .D(LAT_SF_ADD), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid));
    assign y = '0;

endmodule