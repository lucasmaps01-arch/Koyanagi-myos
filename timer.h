#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void timer_init(uint32_t frequency_hz);
uint32_t timer_uptime_seconds(void);
void timer_sleep_ms(uint32_t milliseconds);

#endif
