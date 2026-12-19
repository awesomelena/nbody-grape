module pipe_delay #(
    parameter int W = 1,
    parameter int D = 1,
    parameter bit RESET = 1'b0
) (
    input logic clk,
    input logic rst,
    input logic [W-1:0] d,
    output logic [W-1:0] q
);
    if (D == 0) begin : g_wire
        assign q = d;
    end else begin : g_pipe
        logic [W-1:0] r [D];
        always_ff @(posedge clk) begin
            if (RESET && rst) begin
                for (int k = 0; k < D; k++) r[k] <= '0;
            end else begin
                r[0] <= d;
                for (int k = 1; k < D; k++) r[k] <= r[k-1];
            end
        end
        assign q = r[D-1];
    end
    
endmodule
