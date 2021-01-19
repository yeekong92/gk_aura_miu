/*
 * i2c.h
 *
 *  Created on: 16 Oct 2020
 *      Author: muhammad.ahamd@georgekent.net
 */

#ifndef INC_I2C1_H_
#define INC_I2C1_H_

#include "main.h"

#define I2C1_CFG_TIMING	0x00000708/* 0x00000708 for 100K */

HAL_StatusTypeDef I2C1_Init(void);
HAL_StatusTypeDef I2C1_DeInit(void);
HAL_StatusTypeDef I2C1_MemWrite(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C1_MemRead(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C1_Write(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C1_Read(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
bool I2C1_IsNacked(void);
HAL_StatusTypeDef I2C1_IsDeviceReady(const uint8_t _devAddr, const uint32_t _trials, const uint16_t _timeout);

#endif /* INC_I2C1_H_ */
