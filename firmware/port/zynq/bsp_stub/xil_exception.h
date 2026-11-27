/* declaration stub, see README.md */
#ifndef XIL_EXCEPTION_H
#define XIL_EXCEPTION_H
#include "xil_types.h"
typedef void (*Xil_ExceptionHandler)(void *data);
typedef void (*Xil_InterruptHandler)(void *data);
#define XIL_EXCEPTION_ID_IRQ_INT 5U
void Xil_ExceptionInit(void);
void Xil_ExceptionRegisterHandler(u32 Exception_id, Xil_ExceptionHandler Handler, void *Data);
void Xil_ExceptionEnable(void);
#endif
