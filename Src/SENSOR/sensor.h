/*
 * sensor.h
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_SENSOR_H_
#define SENSOR_SENSOR_H_

#include "main.h"

typedef enum
{
	Tamper,
	MagnetTamper,
	Temperature,
	BatteryVoltage,
	CoulombCounter,
	PositionX,
	PositionY,
	PositionZ,
}SENSOR_t;

void SENSOR_Init(void);
uint32_t SENSOR_GetValue(SENSOR_t _sensorType);
void SENSOR_ClearValue(SENSOR_t _sensorType);
void SENSOR_Task(void);
uint8_t SENSOR_TaskState(void);

#endif /* SENSOR_SENSOR_H_ */
