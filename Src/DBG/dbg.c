/*
 * dbg.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "dbg.h"

void DBG_Putc(void* _p, char _c);

static uint16_t ucDbgHead= 0;
static uint16_t ucDbgTail= 0;
static uint8_t  pucDbgBuf[DBG_CFG_BUF_SIZE];

void DBG_Init(void)
{
	LL_USART_InitTypeDef USART_InitStruct;
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	MGT_EnablePortClock(USART1_TX_GPIO_Port);
	GPIO_InitStruct.Pin= USART1_TX_Pin;
	GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;/*push pull would display a lot of rubbish*/
	GPIO_InitStruct.Pull= LL_GPIO_PULL_UP;
	GPIO_InitStruct.Alternate= LL_GPIO_AF_7;
	LL_GPIO_Init(USART1_TX_GPIO_Port, &GPIO_InitStruct);

	/* Peripheral clock enable */
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);
	LL_RCC_SetUSARTClockSource(LL_RCC_USART1_CLKSOURCE_SYSCLK);

	USART_InitStruct.BaudRate= 230400;
	USART_InitStruct.DataWidth= LL_USART_DATAWIDTH_8B;
	USART_InitStruct.StopBits= LL_USART_STOPBITS_1;
	USART_InitStruct.Parity= LL_USART_PARITY_NONE;
	USART_InitStruct.TransferDirection= LL_USART_DIRECTION_TX_RX;
	USART_InitStruct.OverSampling= LL_USART_OVERSAMPLING_16;
	LL_USART_Init(USART1, &USART_InitStruct);

	LL_USART_ConfigHalfDuplexMode(USART1);

	LL_USART_Enable(USART1);
	/* Polling USART initialisation */
	while((!(LL_USART_IsActiveFlag_TEACK(USART1))) || (!(LL_USART_IsActiveFlag_REACK(USART1))))
	{
	}
}

void DBG_Sleep(void)
{
	//LL_GPIO_SetPinMode(USART1_TX_GPIO_Port, USART1_TX_Pin, LL_GPIO_MODE_ANALOG);
}

void DBG_Awake(void)
{
	//LL_GPIO_SetPinMode(USART1_TX_GPIO_Port, USART1_TX_Pin, LL_GPIO_MODE_ALTERNATE);
	//LL_GPIO_SetAFPin_8_15(USART1_TX_GPIO_Port, USART1_TX_Pin, LL_GPIO_AF_7);
}

__INLINE void DBG_PrintByte(uint8_t _byte)
{
	pucDbgBuf[ucDbgTail++% DBG_CFG_BUF_SIZE]= _byte;
}

void _putchar(char character)/*override funtion for printf_*/
{
	pucDbgBuf[ucDbgTail++% DBG_CFG_BUF_SIZE]= character;
}

uint32_t ticks= 10000;
uint32_t _timestamp= 0, _timestamp2, _timestamp3;

void DBG_Task(void)
{
	static uint8_t _dbgIsAwake= true;

	if(true== LL_USART_IsActiveFlag_TC(USART1))
	{
		if(ucDbgHead!= ucDbgTail)
		{
			if(false== _dbgIsAwake)
			{
				_dbgIsAwake= true;
				DBG_Awake();
			}

			LL_USART_TransmitData8(USART1, pucDbgBuf[ucDbgHead++% DBG_CFG_BUF_SIZE]);
		}
		else
		{
			if(true== _dbgIsAwake)
			{
				_dbgIsAwake= false;
				DBG_Sleep();
			}

//			if(true== MGT_IsAwake(Dbg_TaskId))
//			{
//				_timestamp2= MGT_GetTick();
//				_timestamp3= _timestamp2-_timestamp;
//				DBG_Print("DBG Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
//				MGT_Sleep(Dbg_TaskId, ticks);
//				ticks+= 1000;
//				_timestamp= MGT_GetTick();
//			}
		}
	}
}

void DBG_Flush(void)
{
	static uint8_t _dbgIsAwake= true;

	while(ucDbgHead!= ucDbgTail)
	{
		if(true== LL_USART_IsActiveFlag_TC(USART1))
		{
			if(ucDbgHead!= ucDbgTail)
			{
				if(false== _dbgIsAwake)
				{
					_dbgIsAwake= true;
					DBG_Awake();
				}

				LL_USART_TransmitData8(USART1, pucDbgBuf[ucDbgHead++% DBG_CFG_BUF_SIZE]);
			}
		}
	}
}

MGT_TaskState_t DBG_TaskState(void)
{
	if((false== LL_USART_IsActiveFlag_TC(USART1))
		|| (ucDbgHead!= ucDbgTail))
	{
		return RUN_TaskState;
	}

	return SLEEP_TaskState;
}
