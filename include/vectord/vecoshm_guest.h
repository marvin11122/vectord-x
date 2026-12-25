#ifndef VECTORD_VECOSHM_GUEST_H
#define VECTORD_VECOSHM_GUEST_H

#include "vectord/vecoshm.h"

/* Guest-side VECOSHM: phys host window OR local loopback page */
int  vecoshm_guest_init(void);
int  vecoshm_guest_ready(void);
int  vecoshm_ping(void);              /* send PING, wait DONE or loopback */
u64  vecoshm_request_id(void);
volatile vecoshm_header_t *vecoshm_hdr(void);

#endif
