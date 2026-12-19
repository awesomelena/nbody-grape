module force_chain
    import nbody_types_pkg::*;
(
    input  logic clk,
    input  logic rst,
    input  logic j_in_valid,
    input  jpred_t j_in,
    output logic j_out_valid,
    output jpred_t j_out,
    
    input logic i_load,
    input ipart_t i_next,
    // consts
    input sf_t eps2,
    // result
    output logic res_valid,
    output result_t res
);
    
    always_ff @(posedge clk) begin
        if (rst) j_out_valid <= 1'b0;
        else j_out_valid <= j_in_valid;
        j_out <= j_in;
    end

    // todo...
    assign res_valid = 1'b0;
    assign res = '0;

endmodule
