/*
 * dbg.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "dbg.h"

void DBG_Putc(void* _p, char _c);

static bool  bKeepAwake= false;
static uint16_t ucDbgHead= 0;
static uint16_t ucDbgTail= 0;
static uint8_t  pucDbgBuf[DBG_CONFIG_BUF_SIZE];

void DBG_InitPrintf(void)
{
	init_printf(NULL, DBG_Putc);
}

void DBG_Init(void)
{
	LL_USART_InitTypeDef USART_InitStruct;
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	MGT_EnablePortClock(USART1_TX_GPIO_Port);
	GPIO_InitStruct.Pin= USART1_TX_Pin;
	GPIO_InitStruct.Mode= LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed= LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.OutputType= LL_GPIO_OUTPUT_OPENDRAIN;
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
	DBG_InitPrintf();
}

__INLINE void DBG_PrintByte(uint8_t byte)
{
	pucDbgBuf[ucDbgTail++% DBG_CONFIG_BUF_SIZE]= byte;
}

void DBG_Putc(void* _p, char _c)
{
	pucDbgBuf[ucDbgTail++% DBG_CONFIG_BUF_SIZE]= _c;
}

uint32_t ticks= 10000;
uint32_t _timestamp= 0, _timestamp2, _timestamp3;

void DBG_Task(void)
{
	if(true== LL_USART_IsActiveFlag_TC(USART1))
	{
		if(ucDbgHead!= ucDbgTail)
		{
			bKeepAwake= true;
			LL_USART_TransmitData8(USART1, pucDbgBuf[ucDbgHead++% DBG_CONFIG_BUF_SIZE]);
		}
		else
		{
//			if(true== MGT_IsAwake(Dbg_TaskId))
//			{
//				_timestamp2= MGT_GetTick();
//				_timestamp3= _timestamp2-_timestamp;
//				DBG_Print("DBG Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
//				MGT_Sleep(Dbg_TaskId, ticks);
//				ticks+= 10000;
//				_timestamp= MGT_GetTick();
//			}
		}
	}
}

bool DBG_KeepAwake(void)
{
	if((false== LL_USART_IsActiveFlag_TC(USART1))
		|| (bKeepAwake))
	{
		return true;
	}

	return false;
}
