/*
 * pulsecntr.h
 *
 *  Created on: 13 Jan 2021
 *      Author: h
 */

#ifndef PULSECNTR_PULSECNTR_H_
#define PULSECNTR_PULSECNTR_H_

#include "main.h"

typedef enum
{
  REED_SW_Mode= 0,
  TRACSENSw_Mode= 1, /*TRACSENSw(wmbus) and TRACSENS are exactly the same. WMBUS API given to SMK doesn't have value more than 2, thus we use back value 1*/
  LCSENSE_Mode= 2,
  TRACSENS_Mode= 3,
  MAGSENSE1_Mode= 4,
  ELSTER_PR6_Mode= 5,
  ELSTER_PR7_Mode= 6,
  TRACSENSi_Mode= 7,/*TRACSENS but inverted*/
  PULSECNTR_UNSUPPORTED_Mode,
} PULSECNTR_Mode_t;

typedef enum
{
	UNKNOWN_CounterDirection,
	FORWARD_CounterDirection,
	BACKWARD_CounterDirection,
}PULSECNTR_CounterDirection_t;

typedef enum
{
	NORMAL_CounterMode,
	INVERT_CounterMode,
}PULSECNTR_CounterMode_t;

void PULSECNTR_Init(PULSECNTR_Mode_t _mode_t);
void PULSECNTR_SaveContext(void);
void PULSECNTR_Start(void);
void PULSECNTR_Stop(void);
uint32_t PULSECNTR_Value(void);
float PULSECNTR_ValueInLiter(void);
PULSECNTR_CounterDirection_t PULSECNTR_Direction(void);
float PULSECNTR_ConvertToMeterReading(uint32_t _pulseValue);
int32_t PULSECNTR_ConvertToPulseValue(float _meterReading);
void PULSECNTR_Task(void);
uint8_t PULSECNTR_TaskState(void);


#endif /* PULSECNTR_PULSECNTR_H_ */
