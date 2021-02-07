/*
 * mgt.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include <bc66link.h>
#include "common.h"
#include "mgt.h"
#include "lptim2.h"
#include "sensor.h"
#include "logger.h"
#include "nfctag.h"
#include "pulsecntr.h"
#include "rtc.h"
#include "rtcwkup.h"
#include "msg.h"

static void MGT_InitMCU(void);

MGT_TaskInfo_t pMGT_TaskInfo[MAX_TASKID];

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

void MGT_PreInit(void)
{
	if(SUCCESS== CFG_LoadSystem(&config))
	{
		MGT_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
	}

	MGT_InitMCU();
	PWRMGT_InitStopMode();
}

void MGT_Init(void)
{
	RTCWKUP_Init();
}

static void MGT_InitMCU(void)
{
	/* MCU Configuration--------------------------------------------------------*/
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

	PWRMGT_InitGPIO();
	PWRMGT_InitPower();

	/* Configure the system clock */
	CLKMGT_InitSystemClock();
}

void MGT_Task(void)
{
	/*Extra awake cycle is needed because KeepAwake and Task are called independently.
	 * KeepAwake might already approved sleep condition but Task might just finish sleep inhibited job and switching to next job.
	 * We want to give the Task to check for next job before we sleep.*/

	static uint8_t _extraCycle= MGT_CFG_EXTRA_AWAKE_CYCLE;

	if(
			(0== _extraCycle--)
			&&(false== PULSECNTR_TaskState())
			&&(false== BC66LINK_TaskState())
			&&(false== SENSOR_TaskState())
			&&(false== LOGGER_TaskState())
			&&(false== NFCTAG_TaskState())
			&&(false== MSG_TaskState())
			&&(false== DBG_TaskState())
		)
	{
		uint32_t _timestamp= MGT_GetTick();

		PWRMGT_EnterStopMode2();
		_extraCycle= MGT_CFG_EXTRA_AWAKE_CYCLE;

		uint32_t _timestamp2= MGT_GetTick();
		uint32_t _timestamp3= _timestamp2-_timestamp;
		//DBG_Print("MGT Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
	}
}

uint32_t MGT_GetTick()
{
	return RTC_GetTick_Milisecond();
}

bool MGT_IsAwake(MGT_TaskID_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void MGT_Sleep(MGT_TaskID_t _taskId, uint32_t _periodMs)
{
	//DBG_Print("%s Request sleep for %d ms.\r\n", MGT_GetTaskIdName(_taskId), _periodMs);
	RTCWKUP_Sleep(_taskId, _periodMs);
}

bool MGT_IsTimeout(MGT_TaskID_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void MGT_SetTimeout(MGT_TaskID_t _taskId, uint32_t _periodMs)
{
	RTCWKUP_Sleep(_taskId, _periodMs);
}

void MGT_Delay(uint32_t _periodMs)
{
	LL_mDelay(_periodMs);
}

void MGT_EnablePortClock(GPIO_TypeDef *_gpioPort)
{
	switch((uint32_t)_gpioPort)
	{
		case (uint32_t)GPIOA:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
			break;
		case (uint32_t)GPIOB:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
			break;
		case (uint32_t)GPIOC:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);
			break;
		case (uint32_t)GPIOD:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOD);
			break;
		case (uint32_t)GPIOE:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOE);
			break;
		case (uint32_t)GPIOH:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);
			break;
	}
}

const char* MGT_GetTaskIdName(MGT_TaskID_t _taskId)
{
	 switch(_taskId)
	 {
		 case NoTask_TaskId:
			 return "NoTask";
			 break;
		case M95M01_TaskId:
			 return "M95M01";
			 break;
		case BC66_Phy_TaskId:
			 return "BC66_Phy";
			 break;
		case BC66_Link_TaskId:
			 return "BC66_Link";
			 break;
		case Pulse_Cntr_TaskId:
			 return "Pulse_Cntr";
			 break;
		case Exti_TaskId:
			 return "Exti";
			 break;
		case Meter_Log_TaskId:
			 return "Meter_Log";
			 break;
		case Nbiot_TaskId:
			 return "Nbiot";
			 break;
		case Nbiot_MsgReply_SubTaskId:
			 return "Nbiot_MsgReply";
			 break;
		case Nfc_TaskId:
			 return "Nfc";
			 break;
		case Rtc_TaskId:
			 return "Rtc";
			 break;
		case Msg_TaskId:
			 return "Msg";
			 break;
		case Wmbus_TaskId:
			 return "Wmbus";
			 break;
		case Dbg_TaskId:
			 return "Dbg";
			 break;
		case Sensor_TaskId:
			 return "Sensor";
			 break;
		case McuAdc_TaskId:
			 return "McuAdc";
			 break;
		case MAX_TASKID:
			 return "MAX";
			 break;
		default:
			 return "";
			 break;
	 }
}

void MGT_FailureHandler(void)
{

}
