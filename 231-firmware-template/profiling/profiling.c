#include "profiling.h"

#include "pico/stdlib.h"

typedef struct {
    const char *name;     // NULL — секундомер не заведён
    uint32_t started_us;  // когда запущен
    uint32_t sum_us;      // сумма замеров
    uint32_t count;       // число замеров
    uint32_t max_us;      // максимальный замер
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_MAX_STOPWATCHES];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_MAX_STOPWATCHES)
    {
        return;
    }

    stopwatches[id].name = name;
    stopwatches[id].sum_us = 0;
    stopwatches[id].count = 0;
    stopwatches[id].max_us = 0;
}

void profiling_start(uint32_t id)
{
    if (id >= PROFILING_MAX_STOPWATCHES || stopwatches[id].name == NULL)
    {
        return;
    }

    stopwatches[id].started_us = time_us_32();
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_MAX_STOPWATCHES || stopwatches[id].name == NULL)
    {
        return;
    }

    // Разность беззнаковая, поэтому верна и при переполнении счётчика
    uint32_t elapsed_us = time_us_32() - stopwatches[id].started_us;

    stopwatches[id].sum_us += elapsed_us;
    stopwatches[id].count++;

    if (elapsed_us > stopwatches[id].max_us)
    {
        stopwatches[id].max_us = elapsed_us;
    }
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_MAX_STOPWATCHES || stopwatches[id].name == NULL)
    {
        return false;
    }

    result->name = stopwatches[id].name;
    result->count = stopwatches[id].count;
    result->max_us = stopwatches[id].max_us;
    result->mean_us = stopwatches[id].count > 0
        ? (float)stopwatches[id].sum_us / (float)stopwatches[id].count
        : 0.0f;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t id = 0; id < PROFILING_MAX_STOPWATCHES; id++)
    {
        stopwatches[id].sum_us = 0;
        stopwatches[id].count = 0;
        stopwatches[id].max_us = 0;
    }
}