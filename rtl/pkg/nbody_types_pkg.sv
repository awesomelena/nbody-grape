package nbody_types_pkg;
    import nbody_formats_pkg::*;

    typedef logic [SF_BITS - 1 : 0] sf_t;
    typedef logic signed [POS_BITS - 1: 0] pos_t;
    typedef logic [TIME_BITS - 1 : 0] time_t;
    typedef logic [LIMITS_ID_BITS - 1 : 0] id_t;
    typedef logic signed [ACC_BITS - 1 : 0] acc_t;
    typedef logic signed [15 : 0] scale_t;

    // object j in memory
    typedef struct packed {
        pos_t [2:0] x;
        sf_t [2:0] v;
        sf_t [2:0] a;
        sf_t [2:0] jk;
        sf_t m;
        time_t t;
    } jrec_t;

    // object j after prediction
    typedef struct packed {
        pos_t [2:0] x;
        sf_t [2:0] v;
        sf_t m;
        id_t id;
        logic first;
        logic last;    
    } jpred_t;

    // object i in registers
    typedef struct packed {
        pos_t [2:0] x;
        sf_t [2:0] v;
        scale_t  s_a, s_j, s_phi;
        id_t id;
        logic valid;
    } ipart_t;

    // results of one chain
    typedef struct packed {
        acc_t [2:0] a;
        acc_t [2:0] jk;
        acc_t phi;
        id_t nn_id;
        sf_t nn_r2;
        logic [2:0] ovf;
        id_t id;
    } result_t;

    // todo: resolving latencies
    localparam int LAT_FX2SF = 9;
    localparam int LAT_SF_MUL = 6;
    localparam int LAT_SF_ADD = 13;
    localparam int LAT_SF2FX = 8;
    localparam int LAT_RSQRT = 6;
    localparam int LAT_ACC = 2;

    localparam int LAT_JPRED = 0;
    localparam int LAT_CHAIN = 0;

endpackage