/*
 * modbus.c
 *
 *  Created on: Sep 2, 2025
 *      Author: doguk
 */
#include "main.h"
#include <string.h>
#include "uip.h"
//#include "uiplib.h"
//#include "enc28j60.h"
//#include "uip-conf.h"
//#include "uip_arp.h"
//#include "timer.h"
//#include "tcp_app.h"
//#include "uipopt.h"
//#include "bh1750.h"
#include <stdlib.h>
#include "modbus.h"
//#include "sd_usage.h"

extern RTC_HandleTypeDef hrtc;
// Global holding register alanı
uint16_t holdingRegs[HR_COUNT];

// Sayaçlar ve sistem değişkenleri
uint8_t last_sec = 0;
extern uint32_t arc_daily;
extern uint32_t arc_total;
extern uint8_t  arc_active;
extern float temperature;
extern float lux;
extern uint32_t uptime_sec;
extern uint32_t threshold;
extern uint32_t arc_duration;
extern uint16_t arc_max_duration;
uint8_t prev_day = 0;   // global değişken

uint16_t last_arc_hour  = 0;
uint16_t last_arc_minute= 0;
uint16_t last_arc_second= 0;

void modbus_update_registers(void) {
	RTC_TimeTypeDef sTime;
	RTC_DateTypeDef sDate;

	    // RTC’den oku
		HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
	    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);



	    // Zaman bilgisi → holding registers
	holdingRegs[0] = 2000 + sDate.Year; // HAL RTC 00–99 döndürür → 2025 gibi yap
	holdingRegs[1] = sDate.Month;
	holdingRegs[2] = sDate.Date;
	holdingRegs[3] = sTime.Hours;
	holdingRegs[4] = sTime.Minutes;
	holdingRegs[5] = sTime.Seconds;


	if (sDate.Date != prev_day) {
	    // Gece yarısı geçti → günlük sayaç resetle
	    arc_daily = 0;
	    prev_day = sDate.Date;
	}
    // Sayaçlar (U32 → HI/LO)
    holdingRegs[6] = (arc_daily >> 16) & 0xFFFF;
    holdingRegs[7] = arc_daily & 0xFFFF;

    holdingRegs[8] = (arc_total >> 16) & 0xFFFF;
    holdingRegs[9] = arc_total & 0xFFFF;

    // Flag
    holdingRegs[10] = arc_active ? 1 : 0;

    // Sıcaklık (×10 ölçekli)
    holdingRegs[11] = (int16_t)(temperature * 10);

    // Lux (clamp 16-bit)
    if (lux > 65535) lux = 65535;
    holdingRegs[12] = (uint16_t)lux;

    // Son olay zamanı
    if (arc_active==1){
    		last_arc_hour = sTime.Hours;
    		last_arc_minute = sTime.Minutes;
    		last_arc_second = sTime.Seconds;
    	}
    holdingRegs[13] = last_arc_hour;
    holdingRegs[14] = last_arc_minute;
    holdingRegs[15] = last_arc_second;

    // Uptime
    holdingRegs[16] = (uptime_sec >> 16) & 0xFFFF;
    holdingRegs[17] = uptime_sec & 0xFFFF;

    // SD usage

    /* holdingRegs[18] = (sd_usage >> 16) & 0xFFFF;
    holdingRegs[19] = sd_usage & 0xFFFF;
    */

    // Threshold
    holdingRegs[20] = (threshold >> 16) & 0xFFFF;
    holdingRegs[21] = threshold & 0xFFFF;
}

void modbus_process_commands(void) {
    if (holdingRegs[100] == 1) {
        // Request Modbus Data
        modbus_update_registers();
        holdingRegs[100] = 0;
    }
    if (holdingRegs[101] == 2) {
        arc_daily = 0;
        holdingRegs[101] = 0;
    }
    if (holdingRegs[102] == 3) {
    	arc_total = 0;
        holdingRegs[102] = 0;
    }
    if (holdingRegs[110] == 0x000B) {
        threshold = holdingRegs[111];   // yeni eşik
        holdingRegs[110] = 0;
    }
    if (holdingRegs[112] == 0x000D) {
        arc_max_duration = holdingRegs[113];
        holdingRegs[112] = 0;
    }
    if (holdingRegs[120] == 0x006F) {
        // NTP sync tetik
        // ntp_sync_request = 1;  // senin implemente etmen lazım
        holdingRegs[120] = 0;
    }
}
typedef struct {
    uint16_t trans_id;
    uint16_t proto_id;
    uint16_t length;
    uint8_t  unit_id;
} MBAPHeader;

void modbus_tcp_process(uint8_t *buf, uint16_t len)
{
    if(len < 8) return;

    uint16_t trans_id = (buf[0] << 8) | buf[1];
    uint16_t proto_id = (buf[2] << 8) | buf[3];
    uint16_t length   = (buf[4] << 8) | buf[5];
    uint8_t  unit_id  = buf[6];
    uint8_t  func     = buf[7];

    /* ------------------------------
       READ HOLDING REGISTERS (0x03)
       ------------------------------ */
    if(func == 0x03)
    {
        uint16_t start = (buf[8] << 8) | buf[9];
        uint16_t count = (buf[10] << 8) | buf[11];

        if(start + count > HR_COUNT) return;

        uint8_t resp[260];
        resp[0] = buf[0];
        resp[1] = buf[1];
        resp[2] = 0x00;
        resp[3] = 0x00;
        resp[4] = 0x00;
        resp[5] = 3 + count*2;
        resp[6] = unit_id;
        resp[7] = 0x03;
        resp[8] = count*2;

        for(int i=0;i<count;i++){
            uint16_t v = holdingRegs[start+i];
            resp[9+i*2] = v >> 8;
            resp[10+i*2] = v & 0xFF;
        }

        uip_send(resp, 9 + count*2);
    }


    /* ------------------------------
       WRITE SINGLE REGISTER (0x06)
       ------------------------------ */
    else if(func == 0x06)
    {
        uint16_t reg = (buf[8] << 8) | buf[9];
        uint16_t val = (buf[10] << 8) | buf[11];

        if(reg < HR_COUNT)
            holdingRegs[reg] = val;

        /* Echo response */
        uip_send(buf, 12);
    }


    /* -------------------------------------
       WRITE MULTIPLE REGISTERS (0x10)
       ------------------------------------- */
    else if(func == 0x10)
    {
        uint16_t start = (buf[8] << 8) | buf[9];
        uint16_t count = (buf[10] << 8) | buf[11];
        uint8_t byte_count = buf[12];

        if(start + count > HR_COUNT) return;

        for(int i=0;i<count;i++)
        {
            uint16_t v = (buf[13+i*2] << 8) | buf[14+i*2];
            holdingRegs[start+i] = v;
        }

        /* Write response frame */
        uint8_t resp[12];
        resp[0] = buf[0];
        resp[1] = buf[1];
        resp[2] = 0x00;
        resp[3] = 0x00;
        resp[4] = 0x00;
        resp[5] = 6;      // Length = UnitId + Func + StartHi + StartLo + CountHi + CountLo
        resp[6] = unit_id;
        resp[7] = 0x10;
        resp[8] = buf[8];
        resp[9] = buf[9];
        resp[10] = buf[10];
        resp[11] = buf[11];

        uip_send(resp, 12);
    }
}
