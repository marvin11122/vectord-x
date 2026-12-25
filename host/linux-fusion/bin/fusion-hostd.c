/*
 * fusion-hostd — Debian-side VECOSHM servant + seal keeper
 * Polls phys SHM / POSIX shm, answers guest PING, keeps seal alive.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/mman.h>
#include "../lib/fusion_seal.h"

#define VECOSHM_MAGIC 0x4D48534F43455620ULL
#define VECOSHM_LEGACY 0x4D534F4345562020ULL
#define SHM_PHYS 0x20000000ULL
#define PAGE 4096u

enum { ST_IDLE=0, ST_REQ=1, ST_BUSY=2, ST_DONE=3, ST_ERR=4 };
enum { CMD_PING=1, CMD_STATE=2 };

typedef struct __attribute__((packed)) {
    uint64_t magic;
    uint32_t version;
    uint32_t status;
    uint32_t command;
    uint32_t flags;
    uint64_t request_id;
    uint32_t input_size;
    uint32_t output_size;
    int32_t  result;
    uint32_t reserved;
    uint8_t  input_data[1024];
    uint8_t  output_data[1024];
} vecoshm_t;

static volatile int run = 1;
static void on_sig(int s) { (void)s; run = 0; }

static void *map_phys(void)
{
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) return NULL;
    off_t off = (off_t)(SHM_PHYS & ~0xFFFULL);
    off_t adj = (off_t)SHM_PHYS - off;
    void *m = mmap(NULL, PAGE + (size_t)adj, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off);
    close(fd);
    if (m == MAP_FAILED) return NULL;
    return (uint8_t *)m + adj;
}

static void *map_posix(void)
{
    int fd = open("/dev/shm/vectord_fusion", O_RDWR);
    if (fd < 0) return NULL;
    void *m = mmap(NULL, PAGE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return m == MAP_FAILED ? NULL : m;
}

static void ensure_header(vecoshm_t *h)
{
    if (h->magic != VECOSHM_MAGIC) {
        if (h->magic == VECOSHM_LEGACY || h->magic == 0) {
            h->magic = VECOSHM_MAGIC;
            h->version = 2;
        }
    }
}

static void serve(vecoshm_t *h)
{
    if (h->status != ST_REQ) return;
    h->status = ST_BUSY;
    __sync_synchronize();
    if (h->command == CMD_PING) {
        memcpy(h->output_data, "PONG", 4);
        h->output_size = 4;
        h->result = 0;
    } else if (h->command == CMD_STATE) {
        /* report host time */
        uint64_t t = (uint64_t)time(NULL);
        memcpy(h->output_data, &t, 8);
        h->output_size = 8;
        h->result = 0;
    } else {
        h->result = -1;
        h->output_size = 0;
    }
    __sync_synchronize();
    h->status = ST_DONE;
}

int main(void)
{
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    printf("fusion-hostd starting (Debian × VECTORD fusion)\n");

    void *phys = map_phys();
    void *posix = map_posix();
    if (!phys && !posix) {
        fprintf(stderr, "no SHM mapping available\n");
        return 1;
    }
    printf("  phys=%s posix=%s\n", phys ? "yes" : "no", posix ? "yes" : "no");

    uint64_t loops = 0, served = 0;
    while (run) {
        if (phys) {
            vecoshm_t *h = (vecoshm_t *)phys;
            ensure_header(h);
            if (h->status == ST_REQ) { serve(h); served++; }
            /* refresh seal timestamp lightly every ~10s */
            if ((loops % 1000) == 0) {
                fusion_seal_t *s = (fusion_seal_t *)((uint8_t *)phys + FUSION_SEAL_OFFSET);
                if (s->magic == FUSION_SEAL_MAGIC)
                    s->flags |= FUSION_CAP_LINUX;
            }
        }
        if (posix) {
            vecoshm_t *h = (vecoshm_t *)posix;
            ensure_header(h);
            if (h->status == ST_REQ) { serve(h); served++; }
        }
        loops++;
        usleep(10000); /* 10ms */
        if ((loops % 5000) == 0)
            printf("hostd alive loops=%llu served=%llu\n",
                   (unsigned long long)loops, (unsigned long long)served);
    }
    printf("fusion-hostd stop served=%llu\n", (unsigned long long)served);
    return 0;
}
