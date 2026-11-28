/* poxi_regs.h - register map of the poxi_regs AXI4-Lite peripheral.
 * Must match hw/rtl/poxi_regs.vhd. 
 */
#ifndef POXI_REGS_H
#define POXI_REGS_H

#define POXI_REG_CTRL    0x00u
#define POXI_REG_STATUS  0x04u
#define POXI_REG_TXDATA  0x08u
#define POXI_REG_RXDATA  0x0Cu
#define POXI_REG_LED     0x10u
#define POXI_REG_ID      0x14u

#define POXI_CTRL_START      (1u << 0)
#define POXI_CTRL_DEV_DAC    (1u << 1)
#define POXI_CTRL_DEV_PGA    (2u << 1)
#define POXI_CTRL_DEV_ADC    (3u << 1)
#define POXI_CTRL_DEV_MASK   (3u << 1)
#define POXI_CTRL_CPOL       (1u << 3)
#define POXI_CTRL_CPHA       (1u << 4)
#define POXI_CTRL_LEN24      (1u << 5)

#define POXI_ST_BUSY         (1u << 0)
#define POXI_ST_DONE         (1u << 1)
#define POXI_ST_OVERRUN      (1u << 2)
#define POXI_ST_LED_CONFLICT (1u << 3)
#define POXI_ST_CFG_ERR      (1u << 4)
#define POXI_ST_ERRORS       (POXI_ST_OVERRUN | POXI_ST_LED_CONFLICT | POXI_ST_CFG_ERR)

#define POXI_LED_OFF         0u
#define POXI_LED_IR          (1u << 0)
#define POXI_LED_RED         (1u << 1)

#define POXI_ID_VALUE        0x50580200u

#endif /* POXI_REGS_H */
