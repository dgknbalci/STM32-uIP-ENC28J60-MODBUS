#ifndef __UIP_CONF_H__
#define __UIP_CONF_H__

#include <stdint.h>  // uint8_t gibi tanımlar için
#include <stdio.h>
#include "uip.h"
#include "uipopt.h"
#define DEBUG_PRINTF(...)  printf(__VA_ARGS__)
#include <inttypes.h>

typedef uint8_t                   u8_t;
typedef uint16_t                  u16_t;
typedef unsigned short            uip_stats_t;

#define UIP_CONF_MAX_CONNECTIONS  4
#define UIP_CONF_MAX_LISTENPORTS  10
#define UIP_CONF_BYTE_ORDER       UIP_LITTLE_ENDIAN
#define UIP_CONF_LOGGING          0
#define UIP_CONF_UDP              0
#define UIP_CONF_UDP_CHECKSUMS    1
#define UIP_CONF_TCP 1
#define UIP_CONF_LISTENPORTS      4
#define UIP_CONF_STATISTICS       0
#define UIP_CONF_LLH_LEN         14
#define UIP_CONF_BROADCAST       4
#define UIP_CONF_BUFFER_SIZE     1024
#define UIP_CONF_TCP_MSS         512
#define UIP_CONF_RECEIVE_WINDOW  5840
#define UIP_CONF_QUEUE_CONNS     4


typedef struct {
    char buffer[64];
    uint8_t send_flag;
} uip_tcp_appstate_t;


void tcp_app_call(void);
#endif /* __UIP_CONF_H__ */
