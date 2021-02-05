/*
 * positionsensor.h
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_ACCELEROMETER_H_
#define SENSOR_ACCELEROMETER_H_

#include "main.h"

typedef enum
{
	POSSENSOR_MODE_CUSTOM= 0,
	POSSENSOR_MODE_6D_EXTENDED= 1,
}POSSENSOR_Mode_Typedef;

/*
 * positionsensor.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "positionsensor.h"
#include "lis2dh12.h"

void POSSENSOR_Position_Read(uint16_t *_x, uint16_t *_y, uint16_t *_z);
ErrorStatus POSSENSOR_6DExtended_Setup(void);
void POSSENSOR_6DExtended_Calibrate(uint8_t _6Dthreshold, uint8_t _6DThresholdClearance);
void POSSENSOR_SetupMode(LIS2DH12_Mode_Typedef _mode, uint8_t *_RWRegisters);
void POSSENSOR_Init(void);
void POSSENSOR_Task(void);
uint8_t POSSENSOR_TaskState(void);


#endif /* SENSOR_ACCELEROMETER_H_ */
