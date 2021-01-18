/*
 * positionsensor.c
 *
 *  Created on: 16 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "positionsensor.h"
#include "i2c1.h"

__IO ITStatus POSSENSOR_Interrupt_INT1;
__IO ITStatus POSSENSOR_Interrupt_INT2;

static void POSSENSOR_InitMode(POSSENSOR_Mode_Typedef _mode)
{
	switch(_mode)
	{
		case POSSENSOR_MODE_CUSTOM:
			ACCELERO_LoadRegisters();/*by default this registers array is based on ACCELERO_SetupRemovalTilt and ACCELERO_SetupFreeFall*/
		default:
			break;

		case POSSENSOR_MODE_6D_EXTENDED:
			ACCELERO_SetDefaultRegisterValues();
			ACCELERO_6DExtendedSetup();
			break;
	}
}

void POSSENSOR_Init(void)
{
}

void POSSENSOR_Task(void)
{
	if(SET== POSSENSOR_Interrupt_INT1)
	{
		POSSENSOR_Interrupt_INT1= RESET;
		POSSENSOR_ServiceISR1();
	}

	if(SET== POSSENSOR_Interrupt_INT1)
	{
		POSSENSOR_Interrupt_INT1= RESET;
		POSSENSOR_ServiceISR2();
	}
}

bool POSSENSOR_KeepAwake(void)
{
	return false;
}
