/*
 * mcuadc.h
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_MCUADC_H_
#define SENSOR_MCUADC_H_

#include "main.h"

typedef enum
{
	INIT_COUNTER,
	WAIT_VREFINTRDY,
	START_CONVERSION,
	WAIT_CONVERSION_1_FINISH,
	WAIT_CONVERSION_2_FINISH,
	BACK_OFF,
	WAIT_BACK_OFF,
}MCUADC_States_t;

typedef enum
{
	MCUADC_Error_Calibration_Timeout,
	MCUADC_Error_ARDY_Timeout,
	MCUADC_Error_Conversion_Timeout,
	MCUADC_Error_ADC_Overrun,
	MCUADC_Error_DMA_TE,
}MCUADC_Error_t;

#define MCUADC_CFG_MAX_RETRY					    3
#define MCUADC_CFG_CALIBRATION_TIMEOUT_MS       	((uint32_t)   2)
#define MCUADC_CFG_ENABLE_TIMEOUT_MS            	((uint32_t)   2)
#define MCUADC_CFG_DISABLE_TIMEOUT_MS           	((uint32_t)   2)
#define MCUADC_CFG_STOP_CONVERSION_TIMEOUT_MS   	((uint32_t)   2)
#define MCUADC_CFG_CONVERSION_TIMEOUT_MS        	((uint32_t) 500)
#define MCUADC_CFG_UNITARY_CONVERSION_TIMEOUT_MS	((uint32_t)   2)

void MCUADC_ErrorHandler(MCUADC_Error_t _type);
void MCUADC_Init(void);
uint32_t MCUADC_VRef_GetValue(void);
uint32_t MCUADC_VRef_GetValueMin(void);
uint32_t MCUADC_VRef_GetValueMax(void);
bool MCUADC_VRef_IsLow(void);
int32_t MCUADC_Temperature_GetValue(void);
int32_t MCUADC_Temperature_GetValueMin(void);
int32_t MCUADC_Temperature_GetValueMax(void);
void MCUADC_Task(void);
uint8_t MCUADC_TaskState(void);

#endif /* SENSOR_MCUADC_H_ */
