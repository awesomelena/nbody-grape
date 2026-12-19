#define _DEFAULT_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

#include "nbhw.h"
#include "nbody_regs.h"
#include "nbm_formats.h"

int nbhw_open(nbhw_t *h, const char *uio_dev, size_t map_size) {
    h->fd = open(uio_dev, O_RDWR | O_SYNC);
    if (h->fd < 0) { perror(uio_dev); return -1; }
    h->map_size = map_size;
    void *p = mmap(NULL, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, h->fd, 0);
    if (p == MAP_FAILED) { perror("mmap"); close(h->fd); return -1; }
    h->regs = (volatile uint32_t *)p;
    h->p = nbhw_rd(h, NB_R_P);
    return 0;
}

void nbhw_close(nbhw_t *h) {
    if (h->regs) munmap((void *)h->regs, h->map_size);
    if (h->fd >= 0) close(h->fd);
    h->regs = NULL; h->fd = -1;
}

uint32_t nbhw_rd(const nbhw_t *h, uint32_t off) { return h->regs[off / 4]; }
void nbhw_wr(nbhw_t *h, uint32_t off, uint32_t v) { h->regs[off / 4] = v; }

int nbhw_check(nbhw_t *h) {
    uint32_t want = ((uint32_t)NBM_SF_EXP_BITS << 24) | ((uint32_t)NBM_SF_MAN_BITS << 16) | ((uint32_t)NBM_POS_FRAC << 8) | (uint32_t)NBM_TIME_FRAC;
    uint32_t got = nbhw_rd(h, NB_R_FORMAT_ID);
    if (got != want) {
        fprintf(stderr, "nbhw: FORMAT_ID 0x%08x, ocekivano 0x%08x - stari bitstream?\n", got, want);
        return -1;
    }
    return 0;
}

int nbhw_run_block(nbhw_t *h, uint32_t n_bodies, uint32_t n_act, uint64_t t_now, uint32_t eps2_bits, int timeout_ms) {
    // todo...
    (void)h; (void)n_bodies; (void)n_act; (void)t_now; (void)eps2_bits; (void)timeout_ms;
    return -ENOSYS;
}

int nbhw_dump_call(const char *path, const void *jmem, size_t jbytes, const void *iparts, size_t ibytes, uint64_t t_now, uint32_t eps2)
{
    // todo...
    (void)path; (void)jmem; (void)jbytes; (void)iparts; (void)ibytes; (void)t_now; (void)eps2;
    return -ENOSYS;
}