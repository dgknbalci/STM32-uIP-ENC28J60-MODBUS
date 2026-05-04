/*
 * tcp_app.h
 *
 *  Created on: May 28, 2025
 *      Author: dogukan balci
 */

#ifndef INC_TCP_APP_H_
#define INC_TCP_APP_H_
#include "uip-conf.h"
#include <stdint.h>



void tcp_app_init(void);
void tcp_app_call(void);
void tcp_app(void);
void uip_tcp_appcall(void);

#endif /* INC_TCP_APP_H_ */
