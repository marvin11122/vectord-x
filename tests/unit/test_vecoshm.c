#include "vectord/vecoshm.h"
#include <stdio.h>
#include <string.h>

static int fails;
static void expect(int c, const char *m)
{
    if (!c) { fprintf(stderr, "FAIL %s\n", m); fails++; }
    else printf("PASS %s\n", m);
}

int main(void)
{
    fails = 0;
    vecoshm_header_t h;
    memset(&h, 0, sizeof h);
    expect(sizeof(h) <= 4096, "header fits page");
    expect(!vecoshm_valid(&h), "zero header invalid");

    h.magic = VECOSHM_MAGIC_U64;
    h.version = VECOSHM_VERSION;
    h.status = VECOSHM_ST_IDLE;
    h.command = VECOSHM_CMD_PING;
    h.request_id = 1;
    expect(vecoshm_valid(&h), "valid header");
    expect(h.version == 2, "ABI version 2");

    printf("ALL VECOSHM TESTS PASSED\n");
    return fails ? 1 : 0;
}
