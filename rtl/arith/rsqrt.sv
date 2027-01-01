module rsqrt
    import nbody_types_pkg::*;
    import nbody_formats_pkg::*;
#(
    parameter string TABLE_FILE = "rsqrt_table.mem"
) (
    input logic clk,
    input logic rst,
    input logic in_valid,
    input sf_t r2,
    output logic out_valid,
    output sf_t y
);

    localparam logic signed [11:0] BIAS_S = $signed(12'(SF_BIAS));

    // e == 0 is not allowed so there is no need to check that
    (* rom_style = "block" *) logic [35:0] rom [RSQRT_ENTRIES];
    initial $readmemh(TABLE_FILE, rom);

    // reg 1: e, m
    logic [SF_EXP_BITS-1:0] e_r1;
    logic [SF_MAN_BITS-1:0] m_r1;

    always_ff @(posedge clk) begin
        e_r1 <= r2[SF_BITS-2:SF_MAN_BITS];
        m_r1 <= r2[SF_MAN_BITS-1:0];
    end

    
    logic signed [11:0] e_unb_c;
    logic [RSQRT_INDEX_BITS:0] id_c;

    always_comb begin
        e_unb_c = $signed({{(12 - SF_EXP_BITS){1'b0}}, e_r1}) - BIAS_S;
        id_c = {!e_r1[0], m_r1[SF_MAN_BITS-1:RSQRT_INTERP_BITS]};
    end

    // reg 2
    logic [35:0] word_r2;
    logic [RSQRT_INTERP_BITS-1:0] frac_r2;
    logic signed [11:0] h_r2;

    always_ff @(posedge clk) begin
        word_r2 <= rom[id_c];
        frac_r2 <= m_r1[RSQRT_INTERP_BITS-1:0];
        h_r2 <= e_unb_c >>> 1;
    end

    // reg 3
    logic [35:0] word_r3;
    logic [RSQRT_INTERP_BITS-1:0] frac_r3;
    logic signed [11:0] h_r3;

    always_ff @(posedge clk) begin
        word_r3 <= word_r2;
        frac_r3 <= frac_r2;
        h_r3 <= h_r2;
    end

    // reg 4
    logic [22:0] y0_r4;
    logic [12:0] d_r4;
    logic [RSQRT_INTERP_BITS-1:0] frac_r4;
    logic signed [11:0] h_r4;

    always_ff @(posedge clk) begin
        y0_r4 <= word_r3[35:13];
        d_r4 <= word_r3[12:0];
        frac_r4 <= frac_r3;
        h_r4 <= h_r3;
    end

    // reg 5
    (* use_dsp = "yes" *) logic [19:0] prod_r5;
    logic [22:0] y0_r5;
    logic signed [11:0] h_r5;

    always_ff @(posedge clk) begin
        prod_r5 <= {7'b0, d_r4} * {13'b0, frac_r4};
        y0_r5 <= y0_r4;
        h_r5 <= h_r4;
    end

    // reg 6
    (* use_dsp = "yes" *) logic [29:0] yi_r6;
    logic signed [11:0] h_r6;

    always_ff @(posedge clk) begin
        yi_r6 <= {y0_r5, 7'b0} - {10'b0, prod_r5};
        h_r6 <= h_r5;
    end

    
    logic [29:0] v_c;
    logic [SF_SIG_BITS-1:0] sig_c;
    logic g_c, st_c;

    always_comb begin
        v_c = yi_r6[29] ? yi_r6 : (yi_r6 << 1);
        sig_c = v_c[29:13];
        g_c = v_c[12];
        st_c = |v_c[11:0];
    end

    // reg 7
    logic [SF_SIG_BITS-1:0] sig_r7;
    logic round_r7;
    logic ones_r7;
    logic signed [11:0] exp_r7;

    always_ff @(posedge clk) begin
        sig_r7 <= sig_c;
        round_r7 <= g_c && (st_c || sig_c[0]);
        ones_r7 <= &sig_c;
        exp_r7 <= BIAS_S - h_r6 - $signed({11'b0, !yi_r6[29]});
    end

    // reg 8
    logic [SF_MAN_BITS-1:0] man_c;
    logic signed [11:0] exp_c;

    always_comb begin
        man_c = sig_r7[SF_MAN_BITS-1:0] + SF_MAN_BITS'(round_r7);
        exp_c = exp_r7 + $signed({11'd0, round_r7 && ones_r7});
    end

    always_ff @(posedge clk) begin
        y <= {1'b0, exp_c[SF_EXP_BITS-1:0], man_c};
    end

    pipe_delay #(.W(1), .D(LAT_RSQRT), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

endmodule