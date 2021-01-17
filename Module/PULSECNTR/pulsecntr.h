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
  REED_SW= 0,
  TRACSENSw= 1, /*TRACSENSw(wmbus) and TRACSENS are exactly the same. WMBUS API given to SMK doesn't have value more than 2, thus we use back value 1*/
  LCSENSE= 2,
  TRACSENS= 3,
  MAGSENSE1= 4,
  ELSTER_PR6= 5,
  ELSTER_PR7= 6,
  TRACSENSi= 7,/*TRACSENS but inverted*/
  PULSECNTR_MODE_UNSUPPORTED,
} PULSECNTR_Mode;

void PULSE_CNTR_Init(PULSECNTR_Mode _mode);
void PULSE_CNTR_SaveContext(void);
void PULSE_CNTR_Start(void);
void PULSE_CNTR_Stop(void);
uint32_t PULSE_CNTR_Value(void);
float PULSE_CNTR_ConvertToMeterReading(uint32_t _pulseValue);
uint32_t PULSE_CNTR_BackflowValue(void);
void PULSE_CNTR_Task(void);


#endif /* PULSECNTR_PULSECNTR_H_ */
