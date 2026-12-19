module sf2fx
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t a,
    input scaled_t scale,
    output logic out_valid,
    output acc_t y,
    output logic ovf
);

    // todo: implementation of shift left/right for (e  -bias - man_bits + scale), rne, ovf + saturation
    pipe_delay #(.W(1), .D(LAT_SF2FX), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid));
    assign y = '0;
    assign ovf = 1'b0;

endmodule