#pragma once

#include <stdbool.h>
#include <stdint.h>

// Сколько секундомеров можно завести
#define PROFILING_MAX_STOPWATCHES 8

// Суммы замеров хранятся в 32 битах. Сумма замеров одного секундомера
// переполняется через 2^32 мкс, то есть через 71 минуту. Это ограничение
// надо учитывать при долгой работе: после переполнения среднее неверно,
// и результаты нужно сбросить командой profiling_reset.

typedef struct {
    const char *name;     // имя секундомера
    uint32_t count;       // число замеров
    float mean_us;        // среднее арифметическое, мкс
    uint32_t max_us;      // максимум, мкс
} profiling_result_t;

// Заводит секундомер с номером id. Строка name должна жить всё время работы
// (подойдёт строковый литерал).
void profiling_stopwatch_init(uint32_t id, const char *name);

void profiling_start(uint32_t id);
void profiling_stop(uint32_t id);

// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result);

// Сбрасывает результаты всех секундомеров
void profiling_reset(void);