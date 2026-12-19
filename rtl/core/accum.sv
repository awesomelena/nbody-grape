module accum
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input logic first,
    input logic last,
    input acc_t c,
    input logic c_ovf, 
    output logic done,
    output acc_t sum,
    output logic ovf
);
    // todo: implementation
    assign done = 1'b0;
    assign sum = '0;
    assign ovf = 1'b0;

endmodule
