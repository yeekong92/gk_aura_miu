/*
 * mgt.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "mgt.h"
#include "lptim2.h"

static void MGT_StopMode2_Enter(void);

MGT_TaskInfoTypeDef pMGT_TaskInfo[MAX_TASKID];

static inline void MGT_JumpToProgram(uint32_t programStartAddress, uint32_t programLength, uint32_t programChecksum)
{
	uint32_t calculatedCRC;

	if((((uint32_t)&main)>= programStartAddress)&& (((uint32_t)&main)< (programStartAddress+ programLength)))
	{
		/*no need to jump*/
	}
	else
	{
		/*check if the CRC is valid*/
		LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_CRC);
		int i= programStartAddress;
		for(; i< (programLength/ 4); i+= 4)
		{
			LL_CRC_FeedData32(CRC, ((uint32_t*)i)[0]);
		}

		/* Last bytes specific handling */
		if(0!= (programLength% 4))
		{
			if(1== (programLength% 4))
			{
				LL_CRC_FeedData8(CRC, ((uint8_t*)i)[0]);
			}
			else if(2== (programLength% 4))
			{
				LL_CRC_FeedData16(CRC, ((uint16_t*)i)[0]);
			}
			else if(3== (programLength% 4))
			{
				LL_CRC_FeedData16(CRC, ((uint16_t*)i)[0]); i+= 2;
				LL_CRC_FeedData8(CRC,  ((uint8_t*)i)[0]);
			}
		}
		calculatedCRC= LL_CRC_ReadData32(CRC);
	    LL_AHB1_GRP1_DisableClock(LL_AHB1_GRP1_PERIPH_CRC);

	    /*jump if the CRC is valid*/
	    if(calculatedCRC== programChecksum)
	    {
	    	void *ptr = (void *)programStartAddress;
	    	goto *ptr;
	    }
	}
}

void MGT_Init(void)
{
	if(SUCCESS== CFG_LoadSystem(&config))
	{
		MGT_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
	}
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
		uint32_t _timestamp2= MGT_GetTick();
		uint32_t _timestamp3= _timestamp2-_timestamp;
		DBG_Print("MGT Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
	}
}

uint32_t MGT_GetTick()
{
	return LPTIM2_GetTick();
}

bool MGT_IsAwake(MGT_TaskIDTypeDef _taskId)
{
	return LPTIM2_IsAwake(_taskId);
}

void MGT_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
	LPTIM2_Sleep(_taskId, _periodMs);
}

