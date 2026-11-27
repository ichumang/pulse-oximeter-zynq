/* declaration stub, see README.md. In the BSP several of these are macros. */
#ifndef XSCUTIMER_H
#define XSCUTIMER_H
#include "xil_types.h"
typedef struct {
    u16 DeviceId;
    u32 BaseAddr;
} XScuTimer_Config;
typedef struct {
    XScuTimer_Config Config;
    u32 IsReady;
    u32 IsStarted;
} XScuTimer;
XScuTimer_Config *XScuTimer_LookupConfig(u16 DeviceId);
s32 XScuTimer_CfgInitialize(XScuTimer *InstancePtr, XScuTimer_Config *ConfigPtr, u32 EffectiveAddress);
void XScuTimer_Start(XScuTimer *InstancePtr);
void XScuTimer_Stop(XScuTimer *InstancePtr);
void XScuTimer_LoadTimer(XScuTimer *InstancePtr, u32 Value);
void XScuTimer_EnableAutoReload(XScuTimer *InstancePtr);
void XScuTimer_EnableInterrupt(XScuTimer *InstancePtr);
void XScuTimer_ClearInterruptStatus(XScuTimer *InstancePtr);
#endif
