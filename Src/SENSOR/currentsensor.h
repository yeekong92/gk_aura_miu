/*
 * coulombcounter.h
 *
 *  Created on: 19 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_CURRENTSENSOR_H_
#define SENSOR_CURRENTSENSOR_H_

#include "main.h"

#define CURRSENSOR_CFG_DESIGN_CAPACITY 	19.0/*19AH*/
#define CURRSENSOR_CFG_RSENSE_VALUE 	0.1/*0.1Ohm*/

uint32_t CURRSENSOR_GetQH(void);
uint16_t CURRSENSOR_GetRepCap(void);
uint16_t CURRSENSOR_GetRepSOC(void);
float CURRSENSOR_GetVCell(void);
float CURRSENSOR_GetAvgVCell(void);
float CURRSENSOR_GetCurrent(void);
float CURRSENSOR_GetAvgCurrent(void);
float CURRSENSOR_GetCurrentUsed(void);
void CURRSENSOR_Init(void);
void CURRSENSOR_Task(void);
bool CURRSENSOR_KeepAwake(void);

#endif /* SENSOR_CURRENTSENSOR_H_ */
