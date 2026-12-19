module fx2sf
    import nbody_types_pkg::*;
#(
    parameter int IN_W = 64,
    parameter int FRAC = 48,
) (
    input logic clk,
    input logic rst,
    input logic in_valid,
    input logic signed [IN_W-1 : 0] x,
    output logic out_valid,
    output sf_t y
);

    // todo: implementation
    pipe_delay #(.W(1), .D(LAT_FX2SF), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid));
    assign y = '0;

endmodule