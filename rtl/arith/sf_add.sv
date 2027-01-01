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
    localparam int SUM_W = MA_W + 1;           // 21
    localparam int DW = $clog2(MA_W);       // 5
    localparam int LZC_NW = $clog2(SUM_W + 1);  // 5
    localparam logic signed [11:0] EXP_MAX = $signed(12'((1 << SF_EXP_BITS) - 1));

    sf_t big, sml;
    logic s_big, s_sml, sub;
    logic [SF_EXP_BITS-1:0] e_big, e_sml, d;
    logic [SF_MAN_BITS-1:0] man_big, man_sml;
    logic [MA_W-1:0] ma, mb, mb_sh, lost_mask;
    logic sticky;
    logic [SUM_W-1:0] sum;

    always_comb begin
        if (a[SF_BITS-2:0] >= b[SF_BITS-2:0]) begin
            big = a;
            sml = b;
        end else begin
            big = b;
            sml = a;
        end

        s_big = big[SF_BITS-1];
        e_big = big[SF_BITS-2:SF_MAN_BITS];
        man_big = big[SF_MAN_BITS-1:0];

        s_sml = sml[SF_BITS-1];
        e_sml = sml[SF_BITS-2:SF_MAN_BITS];
        man_sml = sml[SF_MAN_BITS-1:0];

        ma = {1'b1, man_big, 3'b000};
        mb = (e_sml == '0) ? '0 : {1'b1, man_sml, 3'b000};

        d = e_big - e_sml;
        lost_mask = '0;
        sticky = 1'b0;
        if (d >= SF_EXP_BITS'(MA_W)) begin
            mb_sh = {{(MA_W-1){1'b0}}, |mb};
        end else begin
            lost_mask = ({{(MA_W-1){1'b0}}, 1'b1} << d[DW-1:0]) - {{(MA_W-1){1'b0}}, 1'b1};
            sticky = |(mb & lost_mask);
            mb_sh = (mb >> d[DW-1:0]) | {{(MA_W-1){1'b0}}, sticky};
        end

        sub = s_big ^ s_sml;
        sum = sub ? ({1'b0, ma} - {1'b0, mb_sh})
                  : ({1'b0, ma} + {1'b0, mb_sh});
    end

    logic [LZC_NW-1:0] lz;
    lzc #(.W(SUM_W)) u_lzc (
        .x(sum),
        .n(lz)
    );

    logic [SUM_W-1:0] v;
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st, round_up, carry;
    logic [SF_MAN_BITS-1:0] man;
    logic signed [11:0] exp;
    sf_t y_c;

    always_comb begin
        v = sum << lz;

        sig = v[SUM_W-1 -: SF_SIG_BITS];       // v[20:4]
        g = v[SUM_W-1-SF_SIG_BITS];          // v[3]
        st = |v[SUM_W-2-SF_SIG_BITS:0];       // |v[2:0]

        round_up = g && (st || sig[0]);
        carry = round_up && (&sig);
        man = sig[SF_MAN_BITS-1:0] + {{(SF_MAN_BITS-1){1'b0}}, round_up};

        exp = $signed({{(12 - SF_EXP_BITS){1'b0}}, e_big})
            + 12'sd1
            - $signed({{(12 - LZC_NW){1'b0}}, lz})
            + $signed({11'b0, carry});

        if (e_big == '0 || sum == '0 || exp <= 12'sd0) begin
            y_c = '0;
        end else if (exp > EXP_MAX) begin
            y_c = {s_big, {SF_EXP_BITS{1'b1}}, {SF_MAN_BITS{1'b1}}};
        end else begin
            y_c = {s_big, exp[SF_EXP_BITS-1:0], man};
        end
    end

    pipe_delay #(.W(1), .D(LAT_SF_ADD), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

    pipe_delay #(.W(SF_BITS), .D(LAT_SF_ADD), .RESET(1'b0)) u_d (
        .clk(clk), .rst(rst), .d(y_c), .q(y)
    );

endmodule