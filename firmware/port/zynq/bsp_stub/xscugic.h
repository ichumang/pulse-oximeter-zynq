/* declaration stub, see README.md */
#ifndef XSCUGIC_H
#define XSCUGIC_H
#include "xil_exception.h"
#include "xil_types.h"
typedef struct {
    u16 DeviceId;
    u32 CpuBaseAddress;
    u32 DistBaseAddress;
} XScuGic_Config;
typedef struct {
    XScuGic_Config *Config;
    u32 IsReady;
    u32 UnhandledInterrupts;
} XScuGic;
XScuGic_Config *XScuGic_LookupConfig(u16 DeviceId);
s32 XScuGic_CfgInitialize(XScuGic *InstancePtr, XScuGic_Config *ConfigPtr, u32 EffectiveAddr);
s32 XScuGic_Connect(XScuGic *InstancePtr, u32 Int_Id, Xil_InterruptHandler Handler, void *CallBackRef);
void XScuGic_Enable(XScuGic *InstancePtr, u32 Int_Id);
void XScuGic_InterruptHandler(XScuGic *InstancePtr);
#endif
