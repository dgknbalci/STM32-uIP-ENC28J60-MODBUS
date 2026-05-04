/*
 * clock-arch.c
 *
 *  Created on: Jun 19, 2025
 *      Author: doguk
 */
#include "clock-arch.h"
#include <sys/time.h>
#include "main.h"
#include "stm32l0xx_hal.h"
/*---------------------------------------------------------------------------*/
clock_time_t;

clock_time_t clock_time(void) {
    return HAL_GetTick();
}
/*---------------------------------------------------------------------------*/
