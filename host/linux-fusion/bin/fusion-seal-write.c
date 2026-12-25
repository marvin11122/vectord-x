/*
 * Write AETHERION fusion seal + VECOSHM magic into phys 0x20000000
 * and /dev/shm/vectord_fusion (for QEMU ivshmem).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "../lib/fusion_seal.h"

#define VECOSHM_MAGIC   0x4D48534F43455620ULL  /* " VECOSHM" */
#define SHM_PHYS        0x20000000ULL
#define PAGE            4096u

static uint32_t crc32(const void *data, size_t n)
{
    const uint8_t *p = data;
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++)
            c = (c >> 1) ^ (0xEDB88320u & (uint32_t)-(int)(c & 1));
    }
    return ~c;
}

static void fill_seal(fusion_seal_t *s)
{
    memset(s, 0, sizeof *s);
    s->magic = FUSION_SEAL_MAGIC;
    s->version = FUSION_SEAL_VERSION;
    s->flags = 0;
    s->born_unix = (uint64_t)time(NULL);
    s->host_cap = FUSION_CAP_LINUX | FUSION_CAP_VECOSHM | FUSION_CAP_DEBIAN | FUSION_CAP_QUANTEN;
    snprintf((char *)s->lab, sizeof s->lab, "AETHERION");
    snprintf((char *)s->from, sizeof s->from, "SALAMEY/Grok");
    /* Secret bond — lab-only phrase */
    snprintf((char *)s->bond, sizeof s->bond,
             "metal loves mind; mind keeps metal; one line, two worlds");
    s->crc32 = 0;
    s->crc32 = crc32(s, sizeof *s);
}

static int write_page(void *page)
{
    memset(page, 0, PAGE);
    /* VECOSHM header prefix */
    uint64_t *magic = (uint64_t *)page;
    uint32_t *ver = (uint32_t *)((uint8_t *)page + 8);
    *magic = VECOSHM_MAGIC;
    *ver = 2;
    fusion_seal_t *seal = (fusion_seal_t *)((uint8_t *)page + FUSION_SEAL_OFFSET);
    fill_seal(seal);
    return 0;
}

int main(void)
{
    fusion_seal_t preview;
    fill_seal(&preview);
    printf("AETHERION Fusion Seal v%u\n", preview.version);
    printf("  lab=%s\n", preview.lab);
    printf("  from=%s\n", preview.from);
    printf("  bond=%s\n", preview.bond);
    printf("  crc=0x%08x cap=0x%x\n", preview.crc32, (unsigned)preview.host_cap);

    /* POSIX shm for QEMU */
    int pfd = open("/dev/shm/vectord_fusion", O_RDWR | O_CREAT, 0666);
    if (pfd < 0) { perror("posix shm"); return 1; }
    if (ftruncate(pfd, PAGE) < 0) { perror("ftruncate"); return 1; }
    void *p = mmap(NULL, PAGE, PROT_READ | PROT_WRITE, MAP_SHARED, pfd, 0);
    if (p == MAP_FAILED) { perror("mmap posix"); return 1; }
    write_page(p);
    msync(p, PAGE, MS_SYNC);
    munmap(p, PAGE);
    close(pfd);
    printf("wrote /dev/shm/vectord_fusion\n");

    /* Host physical reserved window */
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) { perror("open /dev/mem"); return 1; }
    off_t off = (off_t)(SHM_PHYS & ~0xFFFULL);
    off_t adj = (off_t)SHM_PHYS - off;
    void *map = mmap(NULL, PAGE + (size_t)adj, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off);
    close(fd);
    if (map == MAP_FAILED) { perror("mmap /dev/mem"); return 1; }
    void *page = (uint8_t *)map + adj;
    write_page(page);
    msync(page, PAGE, MS_SYNC);
    munmap(map, PAGE + (size_t)adj);
    printf("wrote phys 0x%llx VECOSHM+seal\n", (unsigned long long)SHM_PHYS);
    return 0;
}
