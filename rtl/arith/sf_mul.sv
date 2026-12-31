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

    logic sa, sb;
    logic [SF_EXP_BITS-1:0] ea_i, eb_i;
    logic [SF_MAN_BITS-1:0] ma_i, mb_i;

    always_comb begin
        sa = a[SF_BITS-1];
        ea_i = a[SF_BITS-2:SF_MAN_BITS];
        ma_i = a[SF_MAN_BITS-1:0];

        sb = b[SF_BITS-1];
        eb_i = b[SF_BITS-2:SF_MAN_BITS];
        mb_i = b[SF_MAN_BITS-1:0];
    end

    // reg 1
    logic [SF_SIG_BITS-1:0] siga_r1, sigb_r1;
    logic [SF_EXP_BITS-1:0] ea_r1, eb_r1;
    logic sy_r1;

    always_ff @(posedge clk) begin
        siga_r1 <= {1'b1, ma_i};
        sigb_r1 <= {1'b1, mb_i};
        ea_r1 <= ea_i;
        eb_r1 <= eb_i;
        sy_r1 <= sa ^ sb;
    end

    // reg 2
    logic [PW-1:0] p_r2;
    logic signed [11:0] exp_r2;
    logic sy_r2;
    logic zero_r2;

    always_ff @(posedge clk) begin
        p_r2 <= siga_r1 * sigb_r1;
        exp_r2 <= $signed({{(12 - SF_EXP_BITS){1'b0}}, ea_r1}) + $signed({{(12 - SF_EXP_BITS){1'b0}}, eb_r1}) - BIAS_S;
        sy_r2 <= sy_r1;
        zero_r2 <= (ea_r1 == '0) || (eb_r1 == '0);
    end

    // reg 3
    logic [PW-1:0] p_r3;
    logic signed [11:0] exp_r3;
    logic sy_r3;
    logic zero_r3;

    always_ff @(posedge clk) begin
        p_r3 <= p_r2;
        exp_r3 <= exp_r2;
        sy_r3 <= sy_r2;
        zero_r3 <= zero_r2;
    end

    // normalization and rne
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st, round_up;
    logic [SF_SIG_BITS:0] sig_r;
    logic signed [11:0] exp_norm, exp_fin;
    logic [SF_MAN_BITS-1:0] man;
    sf_t y_c;
    logic ovf_c;

    always_comb begin
        if (p_r3[PW-1]) begin
            sig = p_r3[PW-1:SF_MAN_BITS+1]; // p_r3[33:17]
            g = p_r3[SF_MAN_BITS];        // p_r3[16]
            st = |p_r3[SF_MAN_BITS-1:0];   // |p_r3[15:0]
            exp_norm = exp_r3 + 12'sd1;
        end else begin
            sig = p_r3[PW-2:SF_MAN_BITS];   // p_r3[32:16]
            g = p_r3[SF_MAN_BITS-1];      // p_r3[15]
            st  = |p_r3[SF_MAN_BITS-2:0];   // |p_r3[14:0]
            exp_norm = exp_r3;
        end

        round_up = g && (st || sig[0]);
        sig_r = {1'b0, sig} + {{SF_SIG_BITS{1'b0}}, round_up};

        if (sig_r[SF_SIG_BITS]) begin
            man = sig_r[SF_MAN_BITS:1];
            exp_fin = exp_norm + 12'sd1;
        end else begin
            man = sig_r[SF_MAN_BITS-1:0];
            exp_fin = exp_norm;
        end

        if (zero_r3 || exp_fin <= 12'sd0) begin
            y_c = '0;
            ovf_c = 1'b0;
        end else if (exp_fin > EXP_MAX) begin
            y_c = {sy_r3, {SF_EXP_BITS{1'b1}}, {SF_MAN_BITS{1'b1}}};
            ovf_c = 1'b1;
        end else begin
            y_c = {sy_r3, exp_fin[SF_EXP_BITS-1:0], man};
            ovf_c = 1'b0;
        end
    end

    // reg 4
    always_ff @(posedge clk) begin
        y <= y_c;
        ovf <= ovf_c;
    end

    pipe_delay #(.W(1), .D(LAT_SF_MUL), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule