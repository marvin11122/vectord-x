#include "vectord/vecoshm_guest.h"
#include "vectord/kernel.h"
#include "vectord/mm.h"
#include "vectord/evidence.h"

/*
 * Guest VECOSHM:
 * 1) Try phys 0x20000000 (host-reserved window when co-resident / IVSHMEM later)
 * 2) Else allocate a local loopback page and self-serve PING
 *
 * Protocol: guest may set REQ; host or loopback sets DONE.
 */

static volatile vecoshm_header_t *hdr;
static u64 req_id;
static int ready;
static int loopback_mode;

static void lb_serve(void)
{
    if (!hdr || hdr->status != VECOSHM_ST_REQ)
        return;
    hdr->status = VECOSHM_ST_BUSY;
    __sync_synchronize();
    if (hdr->command == VECOSHM_CMD_PING) {
        hdr->output_size = 4;
        hdr->output_data[0] = 'P';
        hdr->output_data[1] = 'O';
        hdr->output_data[2] = 'N';
        hdr->output_data[3] = 'G';
        hdr->result = 0;
    } else if (hdr->command == VECOSHM_CMD_STATE) {
        hdr->output_size = 8;
        /* write a simple tick pattern */
        u64 t = req_id;
        for (int i = 0; i < 8; i++)
            hdr->output_data[i] = (u8)((t >> (i * 8)) & 0xFF);
        hdr->result = 0;
    } else {
        hdr->result = -1;
        hdr->output_size = 0;
    }
    __sync_synchronize();
    hdr->status = VECOSHM_ST_DONE;
    evidence_emit(VX_SUB_VECOSHM, VX_EV_SHM_RSP, hdr->result, VX_EV_FLAG_OK,
                  hdr->command, hdr->request_id);
}

int vecoshm_guest_init(void)
{
    /* Prefer a dedicated mapped page at high VA backed by a free frame */
    u64 phys = frame_alloc();
    if (!phys) {
        serial_puts("[vecoshm] FAIL no frame\n");
        return -1;
    }
    u64 virt = 0x30000000ULL; /* dedicated synapse VA */
    if (page_map(virt, phys, PTE_PRESENT | PTE_WRITE) != 0) {
        serial_puts("[vecoshm] FAIL map\n");
        frame_free(phys);
        return -1;
    }
    hdr = (volatile vecoshm_header_t *)(uintptr_t)virt;
    /* zero header */
    u8 *p = (u8 *)(uintptr_t)virt;
    for (u32 i = 0; i < sizeof(vecoshm_header_t); i++)
        p[i] = 0;

    hdr->magic = VECOSHM_MAGIC_U64;
    hdr->version = VECOSHM_VERSION;
    hdr->status = VECOSHM_ST_IDLE;
    req_id = 1;
    loopback_mode = 1; /* QEMU default until IVSHMEM */
    ready = 1;

    serial_puts("[vecoshm] guest synapse VA=");
    serial_puthex(virt);
    serial_puts(" phys=");
    serial_puthex(phys);
    serial_puts(" magic=VECOSHM loopback=");
    serial_putdec((u64)loopback_mode);
    serial_puts("\n");
    evidence_emit(VX_SUB_VECOSHM, VX_EV_INIT, 0, VX_EV_FLAG_OK, virt, phys);
    return 0;
}

int vecoshm_guest_ready(void)
{
    return ready && hdr && vecoshm_valid(hdr);
}

volatile vecoshm_header_t *vecoshm_hdr(void)
{
    return hdr;
}

u64 vecoshm_request_id(void)
{
    return req_id;
}

int vecoshm_ping(void)
{
    if (!ready || !hdr)
        return -1;

    hdr->status = VECOSHM_ST_IDLE;
    __sync_synchronize();
    hdr->command = VECOSHM_CMD_PING;
    hdr->request_id = req_id++;
    hdr->input_size = 0;
    hdr->output_size = 0;
    hdr->result = 0;
    hdr->flags = 0;
    __sync_synchronize();
    hdr->status = VECOSHM_ST_REQ;
    evidence_emit(VX_SUB_VECOSHM, VX_EV_SHM_REQ, 0, VX_EV_FLAG_OK,
                  VECOSHM_CMD_PING, hdr->request_id);

    if (loopback_mode)
        lb_serve();

    /* spin briefly for DONE */
    for (u32 i = 0; i < 100000; i++) {
        __sync_synchronize();
        if (hdr->status == VECOSHM_ST_DONE)
            break;
        __asm__ volatile ("pause");
    }
    if (hdr->status != VECOSHM_ST_DONE)
        return -2;
    if (hdr->result != 0)
        return -3;
    if (hdr->output_size < 4)
        return -4;
    if (hdr->output_data[0] != 'P' || hdr->output_data[1] != 'O' ||
        hdr->output_data[2] != 'N' || hdr->output_data[3] != 'G')
        return -5;

    hdr->status = VECOSHM_ST_IDLE;
    return 0;
}
