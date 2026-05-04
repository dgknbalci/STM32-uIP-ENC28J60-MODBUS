/*
 * tcp_app.c
 *
 *  Created on: May 28, 2025
 *      Author: dogukan balci
 */
#include "stm32l0xx_hal.h"
#include "uip.h"
#include <string.h>
#include <stdio.h>
#include "tcp_app.h"
#include <stdlib.h>
#include <stdint.h>
#include <enc28j60.h>
#include <uip_arp.h>
#include <uipopt.h>
#include <uip-conf.h>
#include <stdint.h>
#include "modbus.h"
float new_lux;
//float previous_lux=0.0f;
float lux=0.0f;
float ext_lux=0.0f;
const char connection[] = "Baglanti kuruldu!\r\n";
uint32_t arc_total = 0;
uint32_t arc_daily = 0;
uint32_t threshold = 100;
uint16_t modbus_registers[1];
static int prev_arc_active = 0;
uint32_t prev_arc_total = 0;
uint8_t  arc_active = 0;
extern uint16_t arc_duration;
uint16_t arc_max_duration = 5;
void send_lux_data(float lux)
{
    uip_tcp_appstate_t *s = (uip_tcp_appstate_t *)&uip_conn->appstate;

    int len = snprintf(s->buffer, sizeof(s->buffer),
                       "Lux: %.2f\r\n", lux);

    if (len > 0) {
        uip_send(s->buffer, len);
    }
}


void tcp_app_call(void)
{
    prev_arc_active = arc_active;

    /* --- PORT 1234 (TCP LUX SERVER) --- */
    if (uip_conn->lport == HTONS(1234))
    {
        /* Yeni bağlantı kurulduysa mesaj gönder */
        if (uip_connected())
        {
            uip_send(connection, strlen(connection));
        }

        /* --- Gelen threshold değeri --- */
        if (uip_newdata())
        {
            uint16_t new_threshold = atof((char *)uip_appdata);

            if (new_threshold > 0)
            {
                threshold = new_threshold;
                arc_total = 0;

                char msg[80];
                snprintf(msg, sizeof(msg),
                         "Threshold %lu\r\n",
                         threshold);

                uip_send(msg, strlen(msg));
            }
        }

        /* --- Threshold kontrolü --- */
        if (lux > threshold)
        {
            arc_active = 1;
            ext_lux = lux;
        }
        else
        {
            arc_active = 0;
        }

        /* --- ARC Transition durumları --- */
        if (prev_arc_active == 1 && arc_active == 0)
        {
            if (arc_max_duration > arc_duration)
            {
                arc_total++;
                arc_daily++;
                arc_duration = 0;
            }
            else
            {
                arc_duration = 0;
            }
        }

        /* --- POLLING (LUX + ALERT GÖNDERME) --- */
        if (uip_poll())
        {
            uip_tcp_appstate_t *s = (uip_tcp_appstate_t *)&uip_conn->appstate;

            /* 1) ALERT mesajı varsa gönder (öncelikli) */
            if (arc_total != prev_arc_total)
            {
                char alert[80];
                snprintf(alert, sizeof(alert),
                         "ALERT #%lu: Lux %.2f > Threshold %lu\r\n",
                         arc_total, ext_lux, threshold);

                uip_send(alert, strlen(alert));
                prev_arc_total = arc_total;
            }
            /* 2) ALERT yoksa LUX gönder */
            else
            {
                send_lux_data(lux);
            }
        }

        /* --- TCP bağlantısı kapandıysa state reset --- */
        if (uip_closed() || uip_aborted() || uip_timedout())
        {
            uip_tcp_appstate_t *s = (uip_tcp_appstate_t *)&uip_conn->appstate;
            s->send_flag = 0;
            threshold = 100;   // Default threshold
        }
    }


    /* --- PORT 502 (MODBUS TCP) --- */
    if (uip_conn->lport == HTONS(502))
    {
        if (uip_newdata())
        {
            modbus_registers[0] = (uint16_t)lux;

            modbus_tcp_process(uip_appdata, uip_datalen());
            modbus_process_commands();
        }
    }


    /* --- TEK NOKTADA ARP + GÖNDERME --- */
    if (uip_len > 0)
    {
        uip_arp_out();
        enc28j60_packet_send(uip_buf, uip_len);
        uip_len = 0;
    }
}

void uip_tcp_appcall(void)
{
    tcp_app_call();
}

