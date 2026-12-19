module mem_sdp #(
    parameter int W = 32,
    parameter int DEPTH = 1024,
    localparam int AW = $clog2(DEPTH)
) (
    input logic wclk,
    input logic we,
    input logic [AW-1:0] waddr,
    input logic [W-1:0] wdata,
    input logic rclk,
    input logic re,
    input logic [AW-1:0] raddr,
    output logic [W-1:0] rdata 
);

    `ifdef NB_USE_XPM
        // todo: implementation using xpm memory
    `else
        logic [W-1:0] mem [DEPTH];
        logic [W-1:0] r1;
        always_ff @(posedge wclk) if (we) mem[waddr] <= wdata;
        always_ff @(posedge rclk) begin
        if (re) begin
            r1 <= mem[raddr];
            rdata <= r1;
        end
    end
    `endif

endmodule