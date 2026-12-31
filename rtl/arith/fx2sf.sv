module fx2sf
    import nbody_types_pkg::*;
    import nbody_formats_pkg::*;
#(
    parameter int IN_W = 64,
    parameter int FRAC = 48
) (
    input logic clk,
    input logic rst,
    input logic in_valid,
    input logic signed [IN_W-1 : 0] x,
    output logic out_valid,
    output sf_t y
);

    localparam logic signed [11:0] EXP_BASE = $signed(12'(63 - FRAC + SF_BIAS));

    // reg 1
    logic signed [IN_W-1:0] x_r1;
    always_ff @(posedge clk) begin
        x_r1 <= x;
    end

    // reg 2
    logic s_r2;
    logic [IN_W-1:0] v_r2;
    logic [IN_W-1:0] x_u1, mag_c;

    always_comb begin
        x_u1 = x_r1;
        mag_c = x_r1[IN_W-1] ? (~x_u1 + {{(IN_W-1){1'b0}}, 1'b1}) : x_u1;
    end

    always_ff @(posedge clk) begin
        s_r2 <= x_r1[IN_W-1];
        v_r2 <= mag_c;
    end

    // reg 3
    logic s_r3;
    logic [IN_W-1:0] v_r3;
    logic [5:0] n_r3;

    always_ff @(posedge clk) begin
        s_r3 <= s_r2;
        if (v_r2[63:32] == '0) begin
            v_r3 <= v_r2 << 32;
            n_r3 <= 6'b100000;
        end else begin
            v_r3 <= v_r2;
            n_r3 <= '0;
        end
    end

    // reg 4
    logic s_r4;
    logic [IN_W-1:0] v_r4;
    logic [5:0] n_r4;

    always_ff @(posedge clk) begin
        s_r4 <= s_r3;
        n_r4 <= n_r3;
        if (v_r3[63:48] == '0) begin
            v_r4 <= v_r3 << 16;
            n_r4[4] <= 1'b1;
        end else begin
            v_r4 <= v_r3;
        end
    end

    // reg 5
    logic s_r5;
    logic [IN_W-1:0] v_r5;
    logic [5:0] n_r5;

    always_ff @(posedge clk) begin
        s_r5 <= s_r4;
        n_r5 <= n_r4;
        if (v_r4[63:56] == '0) begin
            v_r5 <= v_r4 << 8;
            n_r5[3] <= 1'b1;
        end else begin
            v_r5 <= v_r4;
        end
    end

    // reg 6
    logic s_r6;
    logic [IN_W-1:0] v_r6;
    logic [5:0] n_r6;

    always_ff @(posedge clk) begin
        s_r6 <= s_r5;
        n_r6 <= n_r5;
        if (v_r5[63:60] == '0) begin
            v_r6 <= v_r5 << 4;
            n_r6[2] <= 1'b1;
        end else begin
            v_r6 <= v_r5;
        end
    end

    // reg 7
    logic [IN_W-1:0] v7_c, v_r7;
    logic [5:0] n7_c, n_r7;
    logic s_r7;

    always_comb begin
        v7_c = v_r6;
        n7_c = n_r6;
        if (v7_c[63:62] == '0) begin
            n7_c[1] = 1'b1;
            v7_c = v7_c << 2;
        end
        if (!v7_c[63]) begin
            n7_c[0] = 1'b1;
            v7_c = v7_c << 1;
        end
    end

    always_ff @(posedge clk) begin
        s_r7 <= s_r6;
        v_r7 <= v7_c;
        n_r7 <= n7_c;
    end

    // reg 8
    logic [SF_SIG_BITS-1:0] sig_c, sig_r8;
    logic g_c, st_c;
    logic round_r8, ones_r8, zero_r8, s_r8;
    logic signed [11:0] exp_r8;

    always_comb begin
        sig_c = v_r7[63 -: SF_SIG_BITS];       // v_r7[63:47]
        g_c = v_r7[63 - SF_SIG_BITS];        // v_r7[46]
        st_c = |v_r7[62 - SF_SIG_BITS : 0];   // |v_r7[45:0]
    end

    always_ff @(posedge clk) begin
        s_r8 <= s_r7;
        sig_r8 <= sig_c;
        round_r8 <= g_c && (st_c || sig_c[0]);
        ones_r8 <= &sig_c;
        exp_r8 <= EXP_BASE - $signed({6'b0, n_r7});
        zero_r8 <= !v_r7[63];
    end

    // reg 9
    logic carry_c;
    logic [SF_MAN_BITS-1:0] man_c;
    logic signed [11:0] exp_c;

    always_comb begin
        carry_c = round_r8 && ones_r8;
        man_c = sig_r8[SF_MAN_BITS-1:0] + {{(SF_MAN_BITS-1){1'b0}}, round_r8};
        exp_c = exp_r8 + $signed({11'b0, carry_c});
    end

    always_ff @(posedge clk) begin
        if (zero_r8) begin
            y <= '0;
        end else begin
            y <= {s_r8, exp_c[SF_EXP_BITS-1:0], man_c};
        end
    end

    pipe_delay #(.W(1), .D(LAT_FX2SF), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule