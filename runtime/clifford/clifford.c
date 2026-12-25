/* Cl(3,0) geometric algebra — host reference implementation */
#include "vectord/clifford.h"

#ifndef VECTORD_FREESTANDING
#include <math.h>
#else
/* freestanding: no libm — simple approximations if needed later */
static vx_scalar vx_cos(vx_scalar x) { return (vx_scalar)__builtin_cos(x); }
static vx_scalar vx_sin(vx_scalar x) { return (vx_scalar)__builtin_sin(x); }
static vx_scalar vx_sqrt(vx_scalar x) { return (vx_scalar)__builtin_sqrt(x); }
#define cos vx_cos
#define sin vx_sin
#define sqrt vx_sqrt
#define fabs __builtin_fabs
#endif

void vx_mv_zero(vx_multivector *m)
{
    for (int i = 0; i < 8; i++)
        m->c[i] = 0;
}

void vx_mv_scalar(vx_multivector *m, vx_scalar s)
{
    vx_mv_zero(m);
    m->c[0] = s;
}

void vx_mv_vector(vx_multivector *m, vx_scalar x, vx_scalar y, vx_scalar z)
{
    vx_mv_zero(m);
    m->c[1] = x;
    m->c[2] = y;
    m->c[3] = z;
}

void vx_mv_bivector(vx_multivector *m, vx_scalar e12, vx_scalar e23, vx_scalar e31)
{
    vx_mv_zero(m);
    m->c[4] = e12;
    m->c[5] = e23;
    m->c[6] = e31;
}

void vx_mv_gp(const vx_multivector *a, const vx_multivector *b, vx_multivector *out)
{
    const vx_scalar *A = a->c;
    const vx_scalar *B = b->c;
    vx_scalar o[8];
    /* Full Cl(3,0) geometric product (same table as VecOS quanten daemon) */
    o[0] = A[0]*B[0] + A[1]*B[1] + A[2]*B[2] + A[3]*B[3]
         - A[4]*B[4] - A[5]*B[5] - A[6]*B[6] - A[7]*B[7];
    o[1] = A[0]*B[1] + A[1]*B[0] - A[2]*B[4] + A[3]*B[6]
         + A[4]*B[2] - A[5]*B[7] - A[6]*B[3] - A[7]*B[5];
    o[2] = A[0]*B[2] + A[1]*B[4] + A[2]*B[0] - A[3]*B[5]
         - A[4]*B[1] + A[5]*B[3] - A[6]*B[7] - A[7]*B[6];
    o[3] = A[0]*B[3] - A[1]*B[6] + A[2]*B[5] + A[3]*B[0]
         + A[4]*B[7] + A[5]*B[2] - A[6]*B[1] - A[7]*B[4];
    o[4] = A[0]*B[4] + A[1]*B[2] - A[2]*B[1] + A[3]*B[7]
         + A[4]*B[0] - A[5]*B[6] + A[6]*B[5] + A[7]*B[3];
    o[5] = A[0]*B[5] + A[1]*B[7] + A[2]*B[3] - A[3]*B[2]
         + A[4]*B[6] + A[5]*B[0] - A[6]*B[4] + A[7]*B[1];
    o[6] = A[0]*B[6] - A[1]*B[3] + A[2]*B[7] + A[3]*B[1]
         - A[4]*B[5] + A[5]*B[4] + A[6]*B[0] + A[7]*B[2];
    o[7] = A[0]*B[7] + A[1]*B[5] - A[2]*B[6] + A[3]*B[4]
         + A[4]*B[3] + A[5]*B[1] - A[6]*B[2] + A[7]*B[0];
    for (int i = 0; i < 8; i++)
        out->c[i] = o[i];
}

void vx_mv_reverse(const vx_multivector *a, vx_multivector *out)
{
    /* reverse: grades 1,2 flip sign; 0 and 3 stay */
    out->c[0] = a->c[0];
    out->c[1] = -a->c[1];
    out->c[2] = -a->c[2];
    out->c[3] = -a->c[3];
    out->c[4] = -a->c[4];
    out->c[5] = -a->c[5];
    out->c[6] = -a->c[6];
    out->c[7] = a->c[7];
}

void vx_mv_grade(const vx_multivector *a, int k, vx_multivector *out)
{
    vx_mv_zero(out);
    switch (k) {
    case 0: out->c[0] = a->c[0]; break;
    case 1: out->c[1]=a->c[1]; out->c[2]=a->c[2]; out->c[3]=a->c[3]; break;
    case 2: out->c[4]=a->c[4]; out->c[5]=a->c[5]; out->c[6]=a->c[6]; break;
    case 3: out->c[7] = a->c[7]; break;
    default: break;
    }
}

vx_scalar vx_mv_norm(const vx_multivector *a)
{
    vx_multivector r, p;
    vx_mv_reverse(a, &r);
    vx_mv_gp(a, &r, &p);
    vx_scalar s = p.c[0];
    if (s < 0)
        s = -s;
    return (vx_scalar)sqrt((double)s);
}

void vx_mv_rotor(const vx_multivector *B_unit, vx_scalar theta, vx_multivector *R)
{
    /* Active rotation convention: R = cos(θ/2) - B sin(θ/2)
     * so sandwich R v ~R rotates v by +θ in the B plane (e1→e2 for B=e12). */
    vx_scalar half = theta * (vx_scalar)0.5;
    vx_scalar c = (vx_scalar)cos((double)half);
    vx_scalar s = (vx_scalar)sin((double)half);
    vx_mv_zero(R);
    R->c[0] = c;
    R->c[4] = -s * B_unit->c[4];
    R->c[5] = -s * B_unit->c[5];
    R->c[6] = -s * B_unit->c[6];
}

void vx_mv_sandwich(const vx_multivector *R, const vx_multivector *v, vx_multivector *out)
{
    vx_multivector Rr, t, u;
    vx_mv_reverse(R, &Rr);
    vx_mv_gp(R, v, &t);
    vx_mv_gp(&t, &Rr, &u);
    vx_mv_grade(&u, 1, out);
}
