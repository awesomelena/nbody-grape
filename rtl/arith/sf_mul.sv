module sf_mul
    import nbody_formats_pkg::*;
    import nbody_types_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t a,
    input sf_t b,
    output logic out_valid,
    output sf_t y,
    output logic ovf
);

    localparam int PW = 2 * SF_SIG_BITS;
    localparam logic signed [11:0] BIAS_S = $signed(12'(SF_BIAS));
    localparam logic signed [11:0] EXP_MAX = $signed(12'((1 << SF_EXP_BITS) - 1));

    logic sa, sb, sy;
    logic [SF_EXP_BITS-1:0] ea, eb;
    logic [SF_MAN_BITS-1:0] ma, mb;
    logic [PW-1:0] p;
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st, round_up;
    logic [SF_SIG_BITS:0] sig_r;
    logic signed [11:0] exp;
    logic [SF_MAN_BITS-1:0] man;
    sf_t y_c;
    logic ovf_c;
    logic [SF_BITS:0] q_d;

    always_comb begin
        sa = a[SF_BITS-1];
        ea = a[SF_BITS-2:SF_MAN_BITS];
        ma = a[SF_MAN_BITS-1:0];

        sb = b[SF_BITS-1];
        eb = b[SF_BITS-2:SF_MAN_BITS];
        mb = b[SF_MAN_BITS-1:0];

        sy = sa ^ sb;

        // 17 x 17 = 34 bits
        p = {1'b1, ma} * {1'b1, mb};
        exp = $signed({{(12 - SF_EXP_BITS){1'b0}}, ea})
            + $signed({{(12 - SF_EXP_BITS){1'b0}}, eb})
            - BIAS_S;

        // normalization: p is in [1, 4), leading 1 is at the bit 33 or 32
        if (p[PW-1]) begin
            sig = p[PW-1:SF_MAN_BITS+1];     // p[33:17]
            g = p[SF_MAN_BITS];            // p[16]
            st = |p[SF_MAN_BITS-1:0];       // |p[15:0]
            exp = exp + 12'sd1;
        end else begin
            sig = p[PW-2:SF_MAN_BITS];       // p[32:16]
            g = p[SF_MAN_BITS-1];          // p[15]
            st = |p[SF_MAN_BITS-2:0];       // |p[14:0]
        end

        // rne
        round_up = g && (st || sig[0]);
        sig_r    = {1'b0, sig} + {{SF_SIG_BITS{1'b0}}, round_up};

        if (sig_r[SF_SIG_BITS]) begin
            man = sig_r[SF_MAN_BITS:1];
            exp = exp + 12'sd1;
        end else begin
            man = sig_r[SF_MAN_BITS-1:0];
        end

        if (ea == '0 || eb == '0) begin
            y_c = '0;
            ovf_c = 1'b0;
        end else if (exp <= 12'sd0) begin
            y_c = '0;
            ovf_c = 1'b0;
        end else if (exp > EXP_MAX) begin
            y_c = {sy, {SF_EXP_BITS{1'b1}}, {SF_MAN_BITS{1'b1}}};
            ovf_c = 1'b1;
        end else begin
            y_c = {sy, exp[SF_EXP_BITS-1:0], man};
            ovf_c = 1'b0;
        end
    end

    pipe_delay #(.W(1), .D(LAT_SF_MUL), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

    pipe_delay #(.W(SF_BITS + 1), .D(LAT_SF_MUL), .RESET(1'b0)) u_d (
        .clk(clk), .rst(rst), .d({ovf_c, y_c}), .q(q_d)
    );
    assign {ovf, y} = q_d;

endmodule