/*
 * modbus.h
 *
 *  Created on: Sep 2, 2025
 *      Author: doguk
 */

#ifndef INC_MODBUS_H_
#define INC_MODBUS_H_

#include "stm32l0xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

// Toplam register alanı (ihtiyaca göre artırabilirsin)
#define HR_COUNT   200

// Holding register dizisi
extern uint16_t holdingRegs[HR_COUNT];

// Sayaçlar ve sistem değişkenleri
extern uint32_t arc_daily;
extern uint32_t arc_total;
extern uint8_t  arc_active;

extern float temperature;   // °C
extern float lux;           // anlık lux
extern uint32_t uptime_sec; // saniye
extern uint32_t sd_usage;   // % (integer)
extern uint32_t threshold;  // lux threshold
extern uint16_t arc_max_duration;

extern uint16_t rtc_year;
extern uint16_t rtc_month;
extern uint16_t rtc_day;
extern uint16_t rtc_hour;
extern uint16_t rtc_minute;
extern uint16_t rtc_second;

extern uint16_t last_arc_hour;
extern uint16_t last_arc_minute;
extern uint16_t last_arc_second;

// Fonksiyonlar
void modbus_update_registers(void);
void modbus_process_commands(void);
void modbus_tcp_process(uint8_t *buf, uint16_t len);
#endif /* INC_MODBUS_H_ */
