#pragma once

#include <stdbool.h>
#include <stdint.h>

// Время с момента сброса
uint64_t systime_us(void);
uint64_t systime_ms(void);

// true, если с метки *last_us прошло не меньше period_us.
// Метка сдвигается на период, поэтому опоздания не накапливаются.
// Если опоздали больше чем на период, отсчёт начинается заново.
bool systime_period_elapsed(uint64_t *last_us, uint64_t period_us);