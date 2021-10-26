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
} PULSER_Mode_t;

typedef enum
{
	UNKNOWN_CounterDirection,
	FORWARD_CounterDirection,
	BACKWARD_CounterDirection,
}PULSER_CounterDirection_t;

typedef enum
{
	NORMAL_CounterMode,
	INVERT_CounterMode,
}PULSER_CounterMode_t;

typedef enum
{
	NONE_PulserTLVTag= 0,
	GET_PARAMS_PulserTLVTag,
	SET_PARAMS_PulserTLVTag,
	GET_ERRPATT_PARAMS_PulserTLVTag,
	SET_ERRPATT_PARAMS_PulserTLVTag,
	GET_ERRPATT_COUNT_PulserTLVTag,
	SET_ERRPATT_COUNT_PulserTLVTag,
	SET_ERRPATT_USE_COMPENSATED_VALUE_PulserTLVTag,
	GET_PULSE_PulserTLVTag,
	SET_PULSE_PulserTLVTag,
}PULSER_PulserTLVTag_t;

void PULSER_SaveContext(void);
void PULSER_Start(void);
void PULSER_Stop(void);
uint32_t PULSER_Value_Get(void);
void PULSER_Value_Set(int32_t _value);
float PULSER_ValueInLiter_Get(void);
void PULSER_ValueInLiter_Set(float _value);
PULSER_CounterDirection_t PULSER_Direction(void);
float PULSER_ConvertToMeterReading(uint32_t _pulseValue);
int32_t PULSER_ConvertToPulseValue(float _meterReading);
void PULSER_TLVRequest(TLV_t *_tlv);
void PULSER_Init(PULSER_Mode_t _mode_t);
void PULSER_Task(void);
uint8_t PULSER_TaskState(void);


#endif /* PULSECNTR_PULSECNTR_H_ */
