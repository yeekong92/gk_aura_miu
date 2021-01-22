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
	WAIT_CONVERSION_FINISH,
	BACK_OFF,
	WAIT_BACK_OFF,
}ADC_SENSORS_States_TypeDef;

#endif /* SENSOR_MCUADC_H_ */
