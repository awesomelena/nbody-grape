module sf_add
    import nbody_types_pkg::*;
    import nbody_formats_pkg::*;
(
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t a,
    input sf_t b,
    output logic out_valid,
    output sf_t y
);

    localparam int MA_W = SF_SIG_BITS + 3;    // 20 (1 + 16 + G, R, S)
    localparam int WIDE_W = 2 * MA_W;           // 40
    localparam int SUM_W = MA_W + 1;           // 21
    localparam int LZC_NW = $clog2(SUM_W + 1);  // 5

    // reg 1
    sf_t a_r1, b_r1;

    always_ff @(posedge clk) begin
        a_r1 <= a;
        b_r1 <= b;
    end

    // reg 1b: comparison only
    sf_t a_r1b, b_r1b;
    logic swap_r1b;

    always_ff @(posedge clk) begin
        a_r1b <= a_r1;
        b_r1b <= b_r1;
        swap_r1b <= (a_r1[SF_BITS-2:0] < b_r1[SF_BITS-2:0]);
    end

    // reg 2: swap
    sf_t big_r2, sml_r2;

    always_ff @(posedge clk) begin
        big_r2 <= swap_r1b ? b_r1b : a_r1b;
        sml_r2 <= swap_r1b ? a_r1b : b_r1b;
    end

    
    logic s_big_c, s_sml_c;
    logic [SF_EXP_BITS-1:0] e_big_c, e_sml_c, d_c;
    logic [SF_MAN_BITS-1:0] man_big_c, man_sml_c;

    always_comb begin
        s_big_c = big_r2[SF_BITS-1];
        e_big_c = big_r2[SF_BITS-2:SF_MAN_BITS];
        man_big_c = big_r2[SF_MAN_BITS-1:0];

        s_sml_c = sml_r2[SF_BITS-1];
        e_sml_c = sml_r2[SF_BITS-2:SF_MAN_BITS];
        man_sml_c = sml_r2[SF_MAN_BITS-1:0];

        d_c = e_big_c - e_sml_c;
    end

    // reg 3
    logic s_r3, sub_r3, zero_r3;
    logic [SF_EXP_BITS-1:0] e_r3;
    logic [MA_W-1:0] ma_r3, mb_r3;
    logic [4:0] k_r3;

    always_ff @(posedge clk) begin
        s_r3 <= s_big_c;
        sub_r3 <= s_big_c ^ s_sml_c;
        zero_r3 <= (e_big_c == '0);
        e_r3 <= e_big_c;
        ma_r3 <= {1'b1, man_big_c, 3'b000};
        mb_r3 <= (e_sml_c == '0) ? '0 : {1'b1, man_sml_c, 3'b000};
        k_r3 <= d_c[4:0] | {5{|d_c[7:5]}};
    end

    // reg 4
    logic s_r4, sub_r4, zero_r4;
    logic [SF_EXP_BITS-1:0] e_r4;
    logic [MA_W-1:0] ma_r4;
    logic [1:0] klo_r4;
    logic [WIDE_W-1:0] wide_r4;

    always_ff @(posedge clk) begin
        s_r4 <= s_r3;
        sub_r4 <= sub_r3;
        zero_r4 <= zero_r3;
        e_r4 <= e_r3;
        ma_r4 <= ma_r3;
        klo_r4 <= k_r3[1:0];
        wide_r4 <= {mb_r3, {MA_W{1'b0}}} >> {k_r3[4:2], 2'b00};
    end

    // reg 5
    logic s_r5, sub_r5, zero_r5;
    logic [SF_EXP_BITS-1:0] e_r5;
    logic [MA_W-1:0] ma_r5;
    logic [WIDE_W-1:0] wide_r5;

    always_ff @(posedge clk) begin
        s_r5 <= s_r4;
        sub_r5 <= sub_r4;
        zero_r5 <= zero_r4;
        e_r5 <= e_r4;
        ma_r5 <= ma_r4;
        wide_r5 <= wide_r4 >> klo_r4;
    end

    // reg 6
    logic s_r6, sub_r6, zero_r6;
    logic [SF_EXP_BITS-1:0] e_r6;
    logic [MA_W-1:0] ma_r6, mb_r6;

    always_ff @(posedge clk) begin
        s_r6 <= s_r5;
        sub_r6 <= sub_r5;
        zero_r6 <= zero_r5;
        e_r6 <= e_r5;
        ma_r6 <= ma_r5;
        mb_r6 <= {wide_r5[WIDE_W-1:MA_W+1], |wide_r5[MA_W:0]};
    end

    // reg 7
    logic s_r7, zero_r7;
    logic [SF_EXP_BITS-1:0] e_r7;
    logic [SUM_W-1:0] sum_r7;

    always_ff @(posedge clk) begin
        s_r7 <= s_r6;
        zero_r7 <= zero_r6;
        e_r7 <= e_r6;
        sum_r7 <= {1'b0, ma_r6}
                 + ({1'b0, mb_r6} ^ {SUM_W{sub_r6}})
                 + {{(SUM_W-1){1'b0}}, sub_r6};
    end

    logic [LZC_NW-1:0] lz_c;
    lzc #(.W(SUM_W)) u_lzc (
        .x(sum_r7),
        .n(lz_c)
    );

    // reg 8
    logic s_r8, zero_r8;
    logic [SF_EXP_BITS-1:0] e_r8;
    logic [SUM_W-1:0] sum_r8;
    logic [LZC_NW-1:0] lz_r8;

    always_ff @(posedge clk) begin
        s_r8 <= s_r7;
        zero_r8 <= zero_r7;
        e_r8 <= e_r7;
        sum_r8 <= sum_r7;
        lz_r8 <= lz_c;
    end

    // reg 9
    logic s_r9, zero_r9;
    logic [SUM_W-1:0] v_r9;
    logic signed [11:0] exp_r9;

    always_ff @(posedge clk) begin
        s_r9 <= s_r8;
        zero_r9 <= zero_r8;
        v_r9 <= sum_r8 << lz_r8;
        exp_r9 <= $signed({{(12 - SF_EXP_BITS){1'b0}}, e_r8})
                 + 12'sd1
                 - $signed({{(12 - LZC_NW){1'b0}}, lz_r8});
    end

    logic [SF_SIG_BITS-1:0] sig;
    logic g, st;

    always_comb begin
        sig = v_r9[SUM_W-1 -: SF_SIG_BITS]; // v_r9[20:4]
        g = v_r9[SUM_W-1-SF_SIG_BITS];    // v_r9[3]
        st = |v_r9[SUM_W-2-SF_SIG_BITS:0]; // |v_r9[2:0]
    end

    // reg 10
    logic [SF_SIG_BITS-1:0] sig_r10;
    logic round_r10;
    logic ones_r10;
    logic signed [11:0] exp_r10;
    logic s_r10;
    logic zero_r10;

    always_ff @(posedge clk) begin
        sig_r10 <= sig;
        round_r10 <= g && (st || sig[0]);
        ones_r10 <= &sig;
        exp_r10 <= exp_r9;
        s_r10 <= s_r9;
        zero_r10 <= zero_r9 || !v_r9[SUM_W-1];
    end

    // reg 11
    logic [SF_MAN_BITS-1:0] man_r11;
    logic signed [11:0] exp_r11;
    logic s_r11;
    logic zero_r11;

    always_ff @(posedge clk) begin
        man_r11 <= sig_r10[SF_MAN_BITS-1:0] + SF_MAN_BITS'(round_r10);
        exp_r11 <= exp_r10 + $signed({11'd0, round_r10 && ones_r10});
        s_r11 <= s_r10;
        zero_r11 <= zero_r10;
    end

    
    logic under, over;

    always_comb begin
        under = zero_r11 || exp_r11[11] || (exp_r11 == '0); // exp <= 0
        over  = !under && (|exp_r11[10:SF_EXP_BITS]);       // exp > 255
    end

    // reg 12
    always_ff @(posedge clk) begin
        if (under) begin
            y <= '0;
        end else if (over) begin
            y <= {s_r11, {SF_EXP_BITS{1'b1}}, {SF_MAN_BITS{1'b1}}};
        end else begin
            y <= {s_r11, exp_r11[SF_EXP_BITS-1:0], man_r11};
        end
    end

    pipe_delay #(.W(1), .D(LAT_SF_ADD), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule