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

    logic s;
    logic [IN_W-1:0] x_u, mag, v;
    logic [5:0] n;
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st, round_up, carry;
    logic [SF_MAN_BITS-1:0] man;
    logic signed [11:0] exp;
    sf_t y_c;

    always_comb begin
        x_u = x;
        s = x[IN_W-1];
        mag = s ? (~x_u + {{(IN_W-1){1'b0}}, 1'b1}) : x_u;

        // normalization
        v = mag;
        n = '0;
        if (v[63:32] == '0) begin n[5] = 1'b1; v = v << 32; end
        if (v[63:48] == '0) begin n[4] = 1'b1; v = v << 16; end
        if (v[63:56] == '0) begin n[3] = 1'b1; v = v << 8;  end
        if (v[63:60] == '0) begin n[2] = 1'b1; v = v << 4;  end
        if (v[63:62] == '0) begin n[1] = 1'b1; v = v << 2;  end
        if (!v[63]) begin n[0] = 1'b1; v = v << 1;  end

        sig = v[63 -: SF_SIG_BITS];       // v[63:47]
        g = v[63 - SF_SIG_BITS];        // v[46]
        st = |v[62 - SF_SIG_BITS : 0];   // |v[45:0]

        // rne
        round_up = g && (st || sig[0]);
        carry = round_up && (&sig);
        man = carry ? '0 : (sig[SF_MAN_BITS-1:0] + {{(SF_MAN_BITS-1){1'b0}}, round_up});

        exp = EXP_BASE - $signed({6'b0, n}) + $signed({11'b0, carry});

        if (mag == '0)
            y_c = '0;
        else
            y_c = {s, exp[SF_EXP_BITS-1:0], man};
    end

    pipe_delay #(.W(1), .D(LAT_FX2SF), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

    pipe_delay #(.W(SF_BITS), .D(LAT_FX2SF), .RESET(1'b0)) u_d (
        .clk(clk), .rst(rst), .d(y_c), .q(y)
    );

endmodule