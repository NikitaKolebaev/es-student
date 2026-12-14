#include "pi-task/pi-task.h"

#include "systime/systime.h"

// Прикидка: член ряда стоит около 585 тактов, при 125 МГц это 4,7 мкс.
// Порция должна уложиться в 0,5 мс: 500 мкс / 4,7 мкс ≈ 100 членов
#define PI_TERMS_PER_CALL 100

static pi_state_t pi_state;

static uint32_t pi_k;         // номер следующего члена ряда
static uint32_t pi_n;         // сколько членов нужно
static double pi_sum;
static double pi_sign;

static double pi_result;
static uint64_t pi_start_us;
static uint64_t pi_end_us;

void pi_task_init(void)
{
    pi_state = PI_STATE_NOT_STARTED;
}

bool pi_task_start(uint32_t terms)
{
    // Новый расчёт не запускается, пока не закончен текущий
    if (pi_state == PI_STATE_RUNNING || terms == 0)
    {
        return false;
    }

    pi_n = terms;
    pi_k = 0;
    pi_sum = 0.0;
    pi_sign = 1.0;
    pi_start_us = systime_us();
    pi_state = PI_STATE_RUNNING;
    return true;
}

void pi_task_handle(void)
{
    switch (pi_state)
    {
    case PI_STATE_NOT_STARTED:
    case PI_STATE_DONE:
        break;

    case PI_STATE_RUNNING:
    {
        // Конец порции. Возле 4 294 967 295 сумма не помещается в 32 бита
        // и становится маленьким числом, тогда концом порции будет последний член
        uint32_t end = pi_k + PI_TERMS_PER_CALL;
        if (end < pi_k || end > pi_n)
        {
            end = pi_n;
        }

        for (; pi_k < end; pi_k++)
        {
            // Прибавить очередной член ряда: ±1 / (2k + 1)
            pi_sum += pi_sign / (2.0 * pi_k + 1.0);
            pi_sign = -pi_sign;
        }

        if (pi_k == pi_n)
        {
            // Сумма ряда равна π/4
            pi_result = 4.0 * pi_sum;
            pi_end_us = systime_us();
            pi_state = PI_STATE_DONE;
        }
        break;
    }
    }
}

pi_state_t pi_task_get_state(void)
{
    return pi_state;
}

bool pi_task_get_result(double *value, uint32_t *time_ms)
{
    if (pi_state != PI_STATE_DONE)
    {
        return false;
    }

    *value = pi_result;
    *time_ms = (uint32_t)((pi_end_us - pi_start_us) / 1000);
    return true;
}