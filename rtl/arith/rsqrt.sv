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

    logic [35:0] rom [RSQRT_ENTRIES];
    initial $readmemh(TABLE_FILE, rom);

    logic [SF_EXP_BITS-1:0] e;
    logic [SF_MAN_BITS-1:0] m;
    logic signed [11:0] e_unb, h, exp;
    logic p;
    logic [RSQRT_INDEX_BITS:0] id;
    logic [35:0] word;
    logic [22:0] y0;
    logic [12:0] d;
    logic [RSQRT_INTERP_BITS-1:0] frac;
    logic [19:0] prod;
    logic [29:0] yi, v;
    logic [SF_SIG_BITS-1:0] sig;
    logic g, st, round_up, carry;
    logic [SF_MAN_BITS-1:0] man;
    sf_t y_c;

    always_comb begin
        e = r2[SF_BITS-2:SF_MAN_BITS];
        m = r2[SF_MAN_BITS-1:0];

        // e == 0 is not allowed
        e_unb = $signed({{(12 - SF_EXP_BITS){1'b0}}, e}) - BIAS_S;
        p = e_unb[0];
        h = e_unb >>> 1; 

        id = {p, m[SF_MAN_BITS-1:RSQRT_INTERP_BITS]}; // {p, m[15:7]}
        word = rom[id];
        y0 = word[35:13];
        d = word[12:0];
        frac = m[RSQRT_INTERP_BITS-1:0];                // m[6:0]

        prod = {7'b0, d} * {13'b0, frac};
        yi = {y0, 7'b0} - {10'b0, prod};

        v = yi[29] ? yi : (yi << 1);
        sig = v[29:13];
        g = v[12];
        st = |v[11:0];

        round_up = g && (st || sig[0]);
        carry = round_up && (&sig);
        man = sig[SF_MAN_BITS-1:0] + SF_MAN_BITS'(round_up);

        exp = BIAS_S - h - $signed({11'b0, !yi[29]}) + $signed({11'b0, carry});
        y_c = {1'b0, exp[SF_EXP_BITS-1:0], man};
    end

    pipe_delay #(.W(1), .D(LAT_RSQRT), .RESET(1'b1)) u_v (
        .clk(clk), .rst(rst), .d(in_valid), .q(out_valid)
    );

    pipe_delay #(.W(SF_BITS), .D(LAT_RSQRT), .RESET(1'b0)) u_d (
        .clk(clk), .rst(rst), .d(y_c), .q(y)
    ); 

endmodule