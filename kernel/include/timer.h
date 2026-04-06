/*
 * PhoneOS - Timer Header
 * ARM Generic Timer (ARMv8)
 */

#ifndef _TIMER_H
#define _TIMER_H

#include "types.h"

void timer_init(uint32_t hz);
uint64_t timer_get_ticks(void);
void timer_handler(void);   /* IRQ handler */

/* Gecikme fonksiyonları */
void udelay(uint32_t us);
void mdelay(uint32_t ms);

#endif /* _TIMER_H */
