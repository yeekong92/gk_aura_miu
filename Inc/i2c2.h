/*
 * i2c2.h
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahamd@georgekent.net
 */

#ifndef INC_I2C2_H_
#define INC_I2C2_H_

#include "main.h"

#define I2C2_CFG_TIMING	0x00000708/* 0x00000708 for 100K */

HAL_StatusTypeDef I2C2_Init(void);
HAL_StatusTypeDef I2C2_DeInit(void);
HAL_StatusTypeDef I2C2_MemWrite(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C2_MemRead(uint16_t _devAddr, uint16_t _memAddress, uint16_t _memAddSize, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C2_Write(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
HAL_StatusTypeDef I2C2_Read(uint16_t _devAddr, uint8_t *_pData, uint16_t _size, uint32_t _timeout);
bool I2C2_IsNacked(void);
HAL_StatusTypeDef I2C2_IsDeviceReady(const uint8_t _devAddr, const uint32_t _trials, const uint16_t _timeout);

#endif /* INC_I2C2_H_ */
