module nn_track
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input logic first,
    input logic last,
    input logic masked,
    input sf_t r2,
    input id_t j_id,
    output logic done,
    output id_t nn_id,
    output sf_t nn_r2
);
    // todo...
    assign done = 1'b0;
    assign nn_id = '1;
    assign nn_r2 = '1;

endmodule