#include "check.h"
#include "../include/units.h"

int main(void) {
    test_name_ = "test_units";
    units_t u;
    units_init(&u, 1e5, 1.0);
    CHECK_REL(u.M_msun, 1e5, 1e-15, "mass unit");
    CHECK_REL(u.r_pc, 1.0, 1e-15, "length unit");
    CHECK_REL(u.v_kms, 20.73865, 1e-5, "velocity unit [km/s]");
    CHECK_REL(u.t_myr, 0.0471483, 1e-5, "time unit [Myr]");
    CHECK_REL(units_t_to_myr(&u, 100.0), 4.71483, 1e-5, "100 N-body time units [Myr]");

    units_init(&u, 5e3, 2.0); 
    CHECK_REL(u.v_kms, sqrt(G_PC_KMS2_MSUN * 5e3 / 2.0), 1e-12, "v* = sqrt(G M / r)");
    CHECK_REL(u.t_myr, 2.0 / u.v_kms * MYR_PER_PC_KMS, 1e-12, "t* = r / v*");
    return check_done(test_name_);
}
