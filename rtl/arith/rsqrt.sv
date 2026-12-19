module rsqrt
    import nbody_types_pkg::*;
#(
    parameter string TABLE_FILE = "rsqrt_table.mem"
) (
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t r2,
    output logic oout_valid,
    output sf_t y
);

    // todo: implementation
    pipe_delay #(.W(1), .D(LAT_RSQRT), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(oout_valid));
    assign y = '0;

endmodule