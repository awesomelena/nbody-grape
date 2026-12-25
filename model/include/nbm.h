#ifndef NBM_H
#define NBM_H

#include <stdint.h>
#include "nbm_formats.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int sf_exp_bits;
    int sf_man_bits;
    int sf_bias;
    int pos_frac;
    int time_frac;
    int acc_guard; 
    int rsqrt_index_bits;
} nbm_cfg_t;

void nbm_cfg_default(nbm_cfg_t *cfg);


typedef uint32_t sf_t;

#define NBM_TODO_SF ((sf_t)0x0BADu)

sf_t sf_pack(const nbm_cfg_t *c, unsigned sign, unsigned exp, uint32_t man);
void sf_unpack(const nbm_cfg_t *c, sf_t a, unsigned *sign, unsigned *exp, uint32_t *man);
sf_t norm_round(const nbm_cfg_t *c, unsigned sign, uint64_t mag, int e);
sf_t sf_from_double(const nbm_cfg_t *c, double x); 
double sf_to_double(const nbm_cfg_t *c, sf_t a);

sf_t sf_mul(const nbm_cfg_t *c, sf_t a, sf_t b);
sf_t sf_add(const nbm_cfg_t *c, sf_t a, sf_t b);
sf_t sf_neg(const nbm_cfg_t *c, sf_t a);

sf_t sf_from_fixed(const nbm_cfg_t *c, int64_t x, int frac);

int64_t sf_to_fixed(const nbm_cfg_t *c, sf_t a, int scale, int *ovf);

sf_t   nbm_rsqrt(const nbm_cfg_t *c, sf_t r2);

int64_t  fx_shr_rne(int64_t x, int s); 
int64_t  fx_shr_floor(int64_t x, int s); 
uint64_t fx_add_wrap(uint64_t a, uint64_t b); 
int      fx_clz64(uint64_t x); 

typedef struct {    
    int64_t x[3];       
    sf_t v[3];
    sf_t a[3];     
    sf_t jk[3];                                     
    sf_t m;
    uint64_t t;           
} nbm_jrec_t;

typedef struct {     
    int64_t x[3];
    sf_t v[3];
    sf_t m;
    uint16_t id;
} nbm_jpred_t;

typedef struct {   
    int64_t x[3];    
    sf_t v[3];
    int16_t s_a, s_j, s_phi; 
    uint16_t id;
} nbm_ipart_t;

typedef struct {  
    int64_t  a[3], jk[3], phi;  
    uint16_t nn_id;    
    sf_t nn_r2;
    uint8_t ovf;   
} nbm_result_t;

typedef struct {          
    sf_t a[3], jk[3], mu; 
    sf_t r2;
    int masked;  
} nbm_contrib_t;

void nbm_predict_j(const nbm_cfg_t *c, const nbm_jrec_t *j, uint16_t id, uint64_t t_now, nbm_jpred_t *out);       

void nbm_pair(const nbm_cfg_t *c, const nbm_ipart_t *i, const nbm_jpred_t *j, sf_t eps2, nbm_contrib_t *out); 

void nbm_force_block(const nbm_cfg_t *c, const nbm_jrec_t *jmem, int n, const nbm_ipart_t *ip, int n_act, uint64_t t_now, sf_t eps2, nbm_result_t *out);

void nbm_trace_set(int i_id, int j_id);

#ifdef __cplusplus
}
#endif
#endif
