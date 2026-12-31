// lead zero counter
// for now combinational but if it becomes a bottleneck i'll pipeline it
// and make maybe a tree... we'll see

module lzc #(
    parameter int W = 64,
    localparam int NW = $clog2(W + 1)
) (
    input logic [W-1 : 0] x,
    output logic [NW-1 : 0] n
);

    always_comb begin
        n = NW'(W);
        for (int i = 0; i < W; i++) begin
            if (x[i]) begin
                n = NW'(W - 1 - i);
            end
        end
    end

endmodule