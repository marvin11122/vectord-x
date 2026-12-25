/* Host unit tests — Clifford Cl(3,0) reference */
#include "vectord/clifford.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

static int fails;

static void expect(int cond, const char *msg)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        fails++;
    } else {
        printf("PASS: %s\n", msg);
    }
}

static int near(vx_scalar a, vx_scalar b, vx_scalar eps)
{
    return fabs(a - b) < eps;
}

int main(void)
{
    fails = 0;
    vx_multivector e1, e2, e3, e12, p, r;

    vx_mv_vector(&e1, 1, 0, 0);
    vx_mv_vector(&e2, 0, 1, 0);
    vx_mv_vector(&e3, 0, 0, 1);

    /* e1*e1 = 1 */
    vx_mv_gp(&e1, &e1, &p);
    expect(near(p.c[0], 1, 1e-9) && near(p.c[1], 0, 1e-9), "e1*e1 = 1");

    /* e1*e2 = e12 */
    vx_mv_gp(&e1, &e2, &p);
    expect(near(p.c[4], 1, 1e-9), "e1*e2 = e12");

    /* e2*e1 = -e12 */
    vx_mv_gp(&e2, &e1, &p);
    expect(near(p.c[4], -1, 1e-9), "e2*e1 = -e12");

    /* rotor 90° around e12: e1 -> e2 */
    vx_mv_bivector(&e12, 1, 0, 0);
    vx_mv_rotor(&e12, M_PI / 2, &r);
    vx_mv_sandwich(&r, &e1, &p);
    expect(near(p.c[1], 0, 1e-6) && near(p.c[2], 1, 1e-6), "R90: e1 -> e2");

    /* norm of unit vector */
    expect(near(vx_mv_norm(&e1), 1, 1e-9), "||e1||=1");

    /* e1*e2*e3 = e123 */
    vx_mv_gp(&e1, &e2, &p);
    vx_mv_gp(&p, &e3, &r);
    expect(near(r.c[7], 1, 1e-9), "e1 e2 e3 = e123");

    if (fails) {
        fprintf(stderr, "%d failures\n", fails);
        return 1;
    }
    printf("ALL CLIFFORD TESTS PASSED\n");
    return 0;
}
