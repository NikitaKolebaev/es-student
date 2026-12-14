#pragma once

#include <stdbool.h>
#include <stdint.h>

// По умолчанию профилирование включено
#ifndef PROFILING_ENABLED
#define PROFILING_ENABLED 1
#endif

// Сколько секундомеров можно завести
#define PROFILING_MAX_STOPWATCHES 8

// Суммы замеров хранятся в 32 битах. Сумма замеров одного секундомера
// переполняется через 2^32 мкс, то есть через 71 минуту. Это ограничение
// надо учитывать при долгой работе: после переполнения среднее неверно,
// и результаты нужно сбросить командой profiling_reset.

typedef struct {
    const char *name;
    uint32_t count;
    float mean_us;
    uint32_t max_us;
} profiling_result_t;

// Строка name должна жить всё время работы (подойдёт строковый литерал)
void profiling_stopwatch_init(uint32_t id, const char *name);

#if PROFILING_ENABLED
void profiling_start(uint32_t id);
void profiling_stop(uint32_t id);
#else
// Профилирование выключено: вызовы ничего не делают
#define profiling_start(id) ((void)0)
#define profiling_stop(id) ((void)0)
#endif

// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result);

void profiling_reset(void);