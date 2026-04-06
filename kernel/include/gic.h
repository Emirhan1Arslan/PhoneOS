/*
 * PhoneOS - GIC (Generic Interrupt Controller) Header
 * ARM GICv2 - Kirin 620
 */

#ifndef _GIC_H
#define _GIC_H

#include "types.h"

#define MAX_IRQS    256

/* IRQ handler tipi */
typedef void (*irq_handler_t)(unsigned int irq, void *data);

/* GIC API */
void gic_init(void);
void gic_enable_irq(unsigned int irq);
void gic_disable_irq(unsigned int irq);
void gic_set_priority(unsigned int irq, uint8_t priority);
void gic_send_eoi(unsigned int irq);
unsigned int gic_ack_irq(void);     /* IAR okur, IRQ numarası döner */

/* IRQ kayıt/silme */
int  request_irq(unsigned int irq, irq_handler_t handler, void *data, const char *name);
void free_irq(unsigned int irq);

/* Bilinen IRQ numaraları (Kirin 620) */
#define IRQ_TIMER0      29      /* ARM Generic Timer (EL1 physical) */
#define IRQ_UART0       38      /* UART0 */
#define IRQ_UART6       44      /* UART6 (debug) */

#endif /* _GIC_H */
