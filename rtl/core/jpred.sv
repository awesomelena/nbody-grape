module jpred
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input jrec_t jin,
    input id_t id,
    input logic first,
    input logic last,
    input time_t t_now,    
    output logic out_valid,
    output jpred_t jout
);
    // todo: datapath
    pipe_delay #(.W(1), .D(LAT_JPRED), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid));
  assign jout = '0;

endmodule
