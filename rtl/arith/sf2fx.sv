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

    logic s;
    logic [SF_EXP_BITS-1:0] e;
    logic [SF_MAN_BITS-1:0] m;
    logic signed [17:0] t;
    logic [5:0] k;
    logic [WW-1:0] wide;
    logic g, st, round_up;
    logic [ACC_BITS-1:0] mag;
    acc_t y_c;
    logic ovf_c;
    logic [ACC_BITS:0] q_d;

    always_comb begin
        s = a[SF_BITS-1];
        e = a[SF_BITS-2:SF_MAN_BITS];
        m = a[SF_MAN_BITS-1:0];

        // 18 bita: e - bias in [-127, 128] + scale in [-32768, 32767]
        t = $signed({{(18 - SF_EXP_BITS){1'b0}}, e})
          - BIAS_S
          + $signed({{2{scale[15]}}, scale});

        k = 6'(t + 18'sd1);
        wide = {{(ACC_BITS-1){1'b0}}, 1'b1, m} << k;

        g = wide[SF_MAN_BITS];              // wide[16]
        st = |wide[SF_MAN_BITS-1:0];         // |wide[15:0]
        round_up = g && (st || wide[SF_SIG_BITS]); // wide[17]

        mag = {1'b0, wide[WW-1:SF_SIG_BITS]} + {{(ACC_BITS-1){1'b0}}, round_up};

        if (e == '0 || t < -18'sd1) begin
            y_c = '0;
            ovf_c = 1'b0;
        end else if (t > 18'sd62) begin
            if (!s) begin
                y_c = MAX_POS;
                ovf_c = 1'b1;
            end else begin
                y_c = MIN_NEG;
                ovf_c = !(t == 18'sd63 && m == '0);
            end
        end else begin
            y_c = s ? $signed(~mag + {{(ACC_BITS-1){1'b0}}, 1'b1}) : $signed(mag);
            ovf_c = 1'b0;
        end
    end

    pipe_delay #(.W(1), .D(LAT_SF2FX), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

    pipe_delay #(.W(ACC_BITS + 1), .D(LAT_SF2FX), .RESET(1'b0)) u_d (
        .clk(clk), .rst(rst), .d({ovf_c, y_c}), .q(q_d)
    );
    assign {ovf, y} = q_d;

endmodule