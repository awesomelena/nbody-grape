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

    // normalization and rounding
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st;
    logic signed [11:0] exp_norm;

    always_comb begin
        if (p_r3[PW-1]) begin
            sig = p_r3[PW-1:SF_MAN_BITS+1]; // p_r3[33:17]
            g = p_r3[SF_MAN_BITS];          // p_r3[16]
            st = |p_r3[SF_MAN_BITS-1:0];    // |p_r3[15:0]
            exp_norm = exp_r3 + 12'sd1;
        end else begin
            sig = p_r3[PW-2:SF_MAN_BITS];   // p_r3[32:16]
            g = p_r3[SF_MAN_BITS-1];        // p_r3[15]
            st = |p_r3[SF_MAN_BITS-2:0];    // |p_r3[14:0]
            exp_norm = exp_r3;
        end
    end

    // reg 4
    logic [SF_SIG_BITS-1:0] sig_r4;
    logic round_r4;
    logic ones_r4;
    logic signed [11:0] exp_r4;
    logic sy_r4;
    logic zero_r4;

    always_ff @(posedge clk) begin
        sig_r4 <= sig;
        round_r4 <= g && (st || sig[0]);
        ones_r4 <= &sig;
        exp_r4 <= exp_norm;
        sy_r4 <= sy_r3;
        zero_r4 <= zero_r3;
    end

    // reg 5: rounding and exponent correction
    // rounding overflows only when sig is all ones; man is then 0
    logic [SF_MAN_BITS-1:0] man_r5;
    logic signed [11:0] exp_r5;
    logic sy_r5;
    logic zero_r5;

    always_ff @(posedge clk) begin
        man_r5 <= sig_r4[SF_MAN_BITS-1:0] + SF_MAN_BITS'(round_r4);
        exp_r5 <= exp_r4 + $signed({11'd0, round_r4 && ones_r4});
        sy_r5 <= sy_r4;
        zero_r5 <= zero_r4;
    end

    // range check
    logic under, over;

    always_comb begin
        under = zero_r5 || exp_r5[11] || (exp_r5 == '0);   // exp <= 0
        over = !under && (|exp_r5[10:SF_EXP_BITS]);        // exp > 255
    end

    // reg 6
    always_ff @(posedge clk) begin
        ovf <= over;
        if (under) begin
            y <= '0;
        end else if (over) begin
            y <= {sy_r5, {SF_EXP_BITS{1'b1}}, {SF_MAN_BITS{1'b1}}};
        end else begin
            y <= {sy_r5, exp_r5[SF_EXP_BITS-1:0], man_r5};
        end
    end

    pipe_delay #(.W(1), .D(LAT_SF_MUL), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule