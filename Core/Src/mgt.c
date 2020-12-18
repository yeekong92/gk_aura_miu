/*
 * mgt.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "mgt.h"
#include "dbg.h"
#include "utili.h"

static void MGT_StopMode2_Enter(void);

MGT_TaskInfoTypeDef pMGT_TaskInfo[MAX_TASKID];

void MGT_Init(void)
{
}

static void MGT_StopMode2_Enter(void)
{
    LL_PWR_SetPowerMode(LL_PWR_MODE_STOP2); /* Enter STOP 2 mode */
    LL_LPM_EnableDeepSleep();  /* Set SLEEPDEEP bit of Cortex System Control Register */
    __WFI();/* Request Wait For Interrupt */
}

void MGT_Task(void)
{
	if( 	  (false== DBG_KeepAwake())
			&&(false== DBG_KeepAwake())
		)
	{
		uint32_t _timestamp= MGT_GetTick();
		MGT_StopMode2_Enter();
		_timestamp= MGT_GetTick()- _timestamp;
		DBG_Print("Slept for: %d ms.\r\n", _timestamp);
	}
}

