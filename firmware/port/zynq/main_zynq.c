/* main_zynq.c - bare-metal application for the Zynq-7000 PS (Cortex-A9).
 *
 *   SCU private timer, 500 Hz -> frontend_slot_isr()  (one 2 ms slot)
 *   main loop                 -> ppg_push(), telemetry frames over UART
 *
 * Build: Vitis / Xilinx SDK standalone BSP with the poxi_regs IP in the
 * block design. In this repository the file is only compile-checked
 * against declaration stubs (make zynq-check); it has not been built with
 * the vendor tools or run on the board in this form.
 */
#include <stddef.h>
#include <stdint.h>

#include "xil_exception.h"
#include "xil_io.h"
#include "xparameters.h"
#include "xscugic.h"
#include "xscutimer.h"

#include "frontend.h"
#include "poxi_proto.h"
#include "ppg_proc.h"
#include "ring.h"

#ifndef POXI_BASEADDR
#define POXI_BASEADDR XPAR_POXI_REGS_0_BASEADDR
#endif

#define SLOT_HZ 500u
/* The private timer is clocked at CPU/2 and fires every (load + 1) ticks. */
#define TIMER_LOAD ((uint32_t)((XPAR_PS7_CORTEXA9_0_CPU_CLK_FREQ_HZ / 2u) / SLOT_HZ) - 1u)

/* Starting values for bring-up; LED intensity depends on the probe. */
#define RED_DAC_CODE 0x300u
#define IR_DAC_CODE  0x280u
#define PGA_GAIN_X2  1u

extern void outbyte(char c);   /* provided by the standalone BSP stdout */

static uint32_t axi_read(void *ctx, uint32_t offset);
static void axi_write(void *ctx, uint32_t offset, uint32_t value);

static const poxi_bus_t g_bus = { axi_read, axi_write, NULL };
static ring_t     g_ring;
static frontend_t g_fe;
static ppg_proc_t g_proc;
static XScuGic    g_gic;
static XScuTimer  g_timer;

static uint32_t axi_read(void *ctx, uint32_t offset)
{
    (void)ctx;
    return Xil_In32((UINTPTR)POXI_BASEADDR + offset);
}

static void axi_write(void *ctx, uint32_t offset, uint32_t value)
{
    (void)ctx;
    Xil_Out32((UINTPTR)POXI_BASEADDR + offset, value);
}

static void timer_isr(void *ref)
{
    XScuTimer *timer = (XScuTimer *)ref;
    XScuTimer_ClearInterruptStatus(timer);
    frontend_slot_isr(&g_fe);
}

static void uart_send(const uint8_t *buf, size_t len)
{
    size_t i;
    for (i = 0u; i < len; i++) {
        outbyte((char)buf[i]);
    }
}

static int start_slot_timer(void)
{
    XScuGic_Config *gic_cfg = XScuGic_LookupConfig(XPAR_SCUGIC_SINGLE_DEVICE_ID);
    XScuTimer_Config *tmr_cfg = XScuTimer_LookupConfig(XPAR_XSCUTIMER_0_DEVICE_ID);

    if ((gic_cfg == NULL) || (tmr_cfg == NULL)) {
        return XST_FAILURE;
    }
    if (XScuGic_CfgInitialize(&g_gic, gic_cfg, gic_cfg->CpuBaseAddress) != XST_SUCCESS) {
        return XST_FAILURE;
    }
    if (XScuTimer_CfgInitialize(&g_timer, tmr_cfg, tmr_cfg->BaseAddr) != XST_SUCCESS) {
        return XST_FAILURE;
    }
    Xil_ExceptionInit();
    Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_IRQ_INT,
                                 (Xil_ExceptionHandler)XScuGic_InterruptHandler, &g_gic);
    if (XScuGic_Connect(&g_gic, XPAR_SCUTIMER_INTR, (Xil_InterruptHandler)timer_isr,
                        &g_timer) != XST_SUCCESS) {
        return XST_FAILURE;
    }
    XScuGic_Enable(&g_gic, XPAR_SCUTIMER_INTR);
    XScuTimer_EnableAutoReload(&g_timer);
    XScuTimer_LoadTimer(&g_timer, TIMER_LOAD);
    XScuTimer_EnableInterrupt(&g_timer);
    Xil_ExceptionEnable();
    XScuTimer_Start(&g_timer);
    return XST_SUCCESS;
}

int main(void)
{
    const frontend_cfg_t cfg = { RED_DAC_CODE, IR_DAC_CODE, PGA_GAIN_X2 };
    uint8_t frame[POXI_FRAME_MAX];
    acq_sample_t s;
    uint16_t seq = 0u;
    size_t n;
    int fault_sent = 0;

    ring_init(&g_ring);
    ppg_init(&g_proc, NULL);

    if (frontend_init(&g_fe, &g_bus, &g_ring, &cfg) != POXI_OK) {
        ppg_set_fault(&g_proc);
    } else if (start_slot_timer() != XST_SUCCESS) {
        (void)frontend_shutdown(&g_fe);
        ppg_set_fault(&g_proc);
    }

    for (;;) {
        while (ring_pop(&g_ring, &s) != 0) {
            ppg_push(&g_proc, &s);
            n = poxi_frame_raw(frame, sizeof(frame), seq++, &s);
            uart_send(frame, n);
            if ((s.seq % 125u) == 124u) {
                n = poxi_frame_result(frame, sizeof(frame), seq++, &g_proc.res);
                uart_send(frame, n);
            }
        }
        if ((g_fe.faulted != 0u) && (fault_sent == 0)) {
            /* report once; the display side shows no value on FAULT */
            ppg_set_fault(&g_proc);
            n = poxi_frame_result(frame, sizeof(frame), seq++, &g_proc.res);
            uart_send(frame, n);
            fault_sent = 1;
        }
    }
}
