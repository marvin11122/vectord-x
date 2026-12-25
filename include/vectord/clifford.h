/* Cl(3,0) multivector — shared host + (later) guest math */
#ifndef VECTORD_CLIFFORD_H
#define VECTORD_CLIFFORD_H

/* Host builds use double; freestanding guest may use float later */
#ifdef VECTORD_FREESTANDING
typedef float vx_scalar;
#else
typedef double vx_scalar;
#endif

/* Basis: 1, e1, e2, e3, e12, e23, e31, e123 */
typedef struct {
    vx_scalar c[8];
} vx_multivector;

void vx_mv_zero(vx_multivector *m);
void vx_mv_scalar(vx_multivector *m, vx_scalar s);
void vx_mv_vector(vx_multivector *m, vx_scalar x, vx_scalar y, vx_scalar z);
void vx_mv_bivector(vx_multivector *m, vx_scalar e12, vx_scalar e23, vx_scalar e31);

/* Geometric product C = A * B */
void vx_mv_gp(const vx_multivector *a, const vx_multivector *b, vx_multivector *out);

/* Reverse ~A */
void vx_mv_reverse(const vx_multivector *a, vx_multivector *out);

/* Grade projection */
void vx_mv_grade(const vx_multivector *a, int k, vx_multivector *out);

vx_scalar vx_mv_norm(const vx_multivector *a);

/* Rotor from unit bivector B and angle theta: R = cos(θ/2) + sin(θ/2) B */
void vx_mv_rotor(const vx_multivector *B_unit, vx_scalar theta, vx_multivector *R);

/* Sandwich: R * v * ~R  (rotate vector) */
void vx_mv_sandwich(const vx_multivector *R, const vx_multivector *v, vx_multivector *out);

#endif
