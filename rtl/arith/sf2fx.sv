module sf2fx
    import nbody_types_pkg::*;
    import nbody_formats_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t a,
    input scale_t scale,
    output logic out_valid,
    output acc_t y,
    output logic ovf
);

    localparam int WW = ACC_BITS + SF_MAN_BITS; // 80
    localparam logic signed [17:0] BIAS_S = $signed(18'(SF_BIAS));
    localparam acc_t MAX_POS = $signed({1'b0, {(ACC_BITS-1){1'b1}}});
    localparam acc_t MIN_NEG = $signed({1'b1, {(ACC_BITS-1){1'b0}}});

    // reg 1
    logic s_r1;
    logic [SF_EXP_BITS-1:0] e_r1;
    logic [SF_MAN_BITS-1:0] m_r1;
    scale_t scale_r1;

    always_ff @(posedge clk) begin
        s_r1 <= a[SF_BITS-1];
        e_r1 <= a[SF_BITS-2:SF_MAN_BITS];
        m_r1 <= a[SF_MAN_BITS-1:0];
        scale_r1 <= scale;
    end

    // reg 2
    logic s_r2;
    logic [SF_MAN_BITS-1:0] m_r2;
    logic zero_r2;
    logic signed [17:0] t_r2;

    always_ff @(posedge clk) begin
        s_r2 <= s_r1;
        m_r2 <= m_r1;
        zero_r2 <= (e_r1 == '0);
        t_r2 <= $signed({{(18 - SF_EXP_BITS){1'b0}}, e_r1})
                 - BIAS_S
                 + $signed({{2{scale_r1[15]}}, scale_r1});
    end

    // reg 3
    logic s_r3;
    logic [SF_MAN_BITS-1:0] m_r3;
    logic [5:0] k_r3;
    logic under_r3, over_r3, exact_r3;

    always_ff @(posedge clk) begin
        s_r3 <= s_r2;
        m_r3 <= m_r2;
        k_r3 <= t_r2[5:0] + 6'd1;
        under_r3 <= zero_r2 || (t_r2 < -18'sd1);
        over_r3 <= (t_r2 > 18'sd62);
        exact_r3 <= s_r2 && (t_r2 == 18'sd63) && (m_r2 == '0); // -2^63
    end

    // reg 4
    logic s_r4, under_r4, over_r4, exact_r4;
    logic [1:0] klo_r4;
    logic [WW-1:0] wide_r4;

    always_ff @(posedge clk) begin
        s_r4 <= s_r3;
        under_r4 <= under_r3;
        over_r4 <= over_r3;
        exact_r4 <= exact_r3;
        klo_r4 <= k_r3[1:0];
        wide_r4 <= {{(ACC_BITS-1){1'b0}}, 1'b1, m_r3} << {k_r3[5:2], 2'b00};
    end

    // reg 5
    logic s_r5, under_r5, over_r5, exact_r5;
    logic [WW-1:0] wide_r5;

    always_ff @(posedge clk) begin
        s_r5 <= s_r4;
        under_r5 <= under_r4;
        over_r5 <= over_r4;
        exact_r5 <= exact_r4;
        wide_r5 <= wide_r4 << klo_r4;
    end

    // reg 6
    logic g_c, st_c, round_c;
    logic s_r6, under_r6, over_r6, exact_r6;
    logic [ACC_BITS-1:0] q_x_r6;
    logic cin_r6;

    always_comb begin
        g_c = wide_r5[SF_MAN_BITS];                  // wide_r5[16]
        st_c = |wide_r5[SF_MAN_BITS-1:0];             // |wide_r5[15:0]
        round_c = g_c && (st_c || wide_r5[SF_SIG_BITS]); // wide_r5[17]
    end

    always_ff @(posedge clk) begin
        s_r6 <= s_r5;
        under_r6 <= under_r5;
        over_r6 <= over_r5;
        exact_r6 <= exact_r5;
        q_x_r6 <= {1'b0, wide_r5[WW-1:SF_SIG_BITS]} ^ {ACC_BITS{s_r5}};
        cin_r6 <= round_c ^ s_r5;
    end

    // reg 7
    logic s_r7, under_r7, over_r7, exact_r7;
    logic [ACC_BITS-1:0] res_r7;

    always_ff @(posedge clk) begin
        s_r7 <= s_r6;
        under_r7 <= under_r6;
        over_r7 <= over_r6;
        exact_r7 <= exact_r6;
        res_r7 <= q_x_r6 + {{(ACC_BITS-1){1'b0}}, cin_r6};
    end

    // reg 8
    always_ff @(posedge clk) begin
        ovf <= !under_r7 && over_r7 && !exact_r7;
        if (under_r7)
            y <= '0;
        else if (over_r7)
            y <= s_r7 ? MIN_NEG : MAX_POS;
        else
            y <= $signed(res_r7);
    end

    pipe_delay #(.W(1), .D(LAT_SF2FX), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule