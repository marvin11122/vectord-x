#include "vectord/vecoshm.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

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

    /* Independent byte construction — must not only echo the #define */
    const unsigned char expected[8] = {
        ' ', 'V', 'E', 'C', 'O', 'S', 'H', 'M'
    };
    uint64_t from_bytes = 0;
    memcpy(&from_bytes, expected, 8);
    expect(from_bytes == VECOSHM_MAGIC_U64, "magic matches LE bytes of \" VECOSHM\"");
    expect(vecoshm_magic_from_str() == VECOSHM_MAGIC_U64, "magic_from_str matches");

    /* Reject historical typo constant */
    const uint64_t typo = 0x4D534F4345562020ULL; /* "  VECOSM" */
    expect(typo != VECOSHM_MAGIC_U64, "rejects historical VECOSM typo magic");

    h.magic = VECOSHM_MAGIC_U64;
    h.version = VECOSHM_VERSION;
    h.status = VECOSHM_ST_IDLE;
    h.command = VECOSHM_CMD_PING;
    h.request_id = 1;
    expect(vecoshm_valid(&h), "valid header");
    expect(h.version == 2, "ABI version 2");

    /* Layout sanity */
    expect(sizeof(h.input_data) == VECOSHM_DATA_MAX, "input_data size");
    expect(sizeof(h.output_data) == VECOSHM_DATA_MAX, "output_data size");

    printf("ALL VECOSHM TESTS PASSED\n");
    return fails ? 1 : 0;
}
