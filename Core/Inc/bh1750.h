/*
 * bh1750.h
 *
 *  Created on: Jun 18, 2025
 *      Author: doguk
 */

#ifndef INC_BH1750_H_
#define INC_BH1750_H_

#include "stm32l0xx_hal.h"

#define BH1750_ADDR             (0x23 << 1)
#define BH1750_POWER_ON         0x01
#define BH1750_CONT_H_RES_MODE  0x10




void BH1750_Init(I2C_HandleTypeDef *hi2c);
float BH1750_ReadLux(I2C_HandleTypeDef *hi2c);
uint8_t BH1750_IsDeviceReady(I2C_HandleTypeDef *hi2c);

#endif /* INC_BH1750_H_ */
