/*
 * bh1750.c
 *
 *  Created on: Jun 18, 2025
 *      Author: doguk
 */
#include "bh1750.h"
#include <stdint.h>

void BH1750_Init(I2C_HandleTypeDef *hi2c) {
    uint8_t cmd = BH1750_POWER_ON;
    HAL_I2C_Master_Transmit(hi2c, BH1750_ADDR, &cmd, 1, 100);
    HAL_Delay(10);

    cmd = BH1750_CONT_H_RES_MODE;
    HAL_I2C_Master_Transmit(hi2c, BH1750_ADDR, &cmd, 1, 100);
}

uint8_t BH1750_IsDeviceReady(I2C_HandleTypeDef *hi2c) {
    return (HAL_I2C_IsDeviceReady(hi2c, BH1750_ADDR, 3, 100) == HAL_OK);
}
float BH1750_ReadLux(I2C_HandleTypeDef *hi2c) {
    uint8_t data[2];
    HAL_StatusTypeDef status;

    status = HAL_I2C_Master_Receive(hi2c, BH1750_ADDR, data, 2, 100);
    if (status != HAL_OK) {
        return -1.0f;
    }

    if (data[0] == 0 && data[1] == 0) {
        return 0.0f;
    }

    uint16_t raw = (data[0] << 8) | data[1];
    return raw / 1.2f;
}

