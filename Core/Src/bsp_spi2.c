/*
 * bsp_spi2.c
 *
 *  Created on: Jun 28, 2025
 *      Author: dogukan balci
 */

#include "bsp_spi2.h"
#include "main.h"
#include "stm32l0xx_hal.h"

extern SPI_HandleTypeDef hspi2;

void BSP_ConfigSPI2(void)
{

}

uint8_t BSP_SPI1SendByte(uint8_t byte)
{
    uint8_t received = 0;
    HAL_SPI_TransmitReceive(&hspi2, &byte, &received, 1, HAL_MAX_DELAY);
    return received;
}

uint8_t BSP_SPI1ReceiveByte(void)
{
    uint8_t dummy = 0xFF;
    uint8_t received = 0;
    HAL_SPI_TransmitReceive(&hspi2, &dummy, &received, 1, HAL_MAX_DELAY);
    return received;
}
