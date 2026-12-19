#ifndef NBHW_H
#define NBHW_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int fd;
    volatile uint32_t *regs;
    size_t map_size;
    uint32_t p; 
} nbhw_t;

int nbhw_open(nbhw_t *h, const char *uio_dev, size_t map_size);
void nbhw_close(nbhw_t *h);
uint32_t nbhw_rd(const nbhw_t *h, uint32_t off);
void nbhw_wr(nbhw_t *h, uint32_t off, uint32_t v);

int nbhw_check(nbhw_t *h);

int nbhw_run_block(nbhw_t *h, uint32_t n_bodies, uint32_t n_act, uint64_t t_now, uint32_t eps2_bits, int timeout_ms);

int nbhw_dump_call(const char *path, const void *jmem, size_t jbytes, const void *iparts, size_t ibytes, uint64_t t_now, uint32_t eps2);

#endif
