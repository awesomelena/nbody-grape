#ifndef NBODY_REGS_H
#define NBODY_REGS_H

#define NB_R_CTRL 0x00  
#define NB_R_STATUS 0x04 
#define NB_R_N_BODIES 0x08
#define NB_R_N_ACT 0x0C
#define NB_R_T_NOW_LO 0x10
#define NB_R_T_NOW_HI 0x14
#define NB_R_EPS2 0x18 
#define NB_R_CYCLES 0x1C 
#define NB_R_STALL 0x20 
#define NB_R_VERSION 0x24 
#define NB_R_P 0x28  
#define NB_R_FORMAT_ID 0x2C 

#define NB_CTRL_START (1u << 0)
#define NB_CTRL_SRST (1u << 1)
#define NB_CTRL_ECHO (1u << 2)
#define NB_ST_DONE (1u << 0)
#define NB_ST_BUSY (1u << 1)
#define NB_ST_OVF (1u << 2)
#define NB_ST_FIFO_ERR (1u << 3)

#endif