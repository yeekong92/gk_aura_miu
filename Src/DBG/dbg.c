/*
 * dbg.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "dbg.h"

void DBG_Putc(void* _p, char _c);

static uint16_t ucDbgHead[2]= {0, 0};
static uint16_t ucDbgTail[2]= {0, 0};
static uint8_t  pucDbgBuf[2][DBG_CFG_BUF_SIZE];

static char pcChannelMarker[]= "  <dbg#0>";/*space added in front cos sometimes to overcome nbiot initial noise*/
static char *cChannel;
static uint8_t cChannelInd;

void DBG_Init(void)
{
	LL_USART_InitTypeDef USART_InitStruct;
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	SYS_EnablePortClock(USART1_TX_GPIO_Port);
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

	USART_InitStruct.BaudRate= 230400;//230400, 460800, 921600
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

	cChannel= pcChannelMarker+ 7;
	cChannelInd= 0;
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

void _putchar(char character)/*override funtion for printf_*/
{
	pucDbgBuf[0][ucDbgTail[0]++% DBG_CFG_BUF_SIZE]= character;
}

__INLINE void DBG_PrintByte(uint8_t _byte)
{
	pucDbgBuf[1][ucDbgTail[1]++% DBG_CFG_BUF_SIZE]= _byte;
}

uint32_t ticks= 10000;
uint32_t _timestamp= 0, _timestamp2, _timestamp3;

void DBG_Task(void)
{
	static uint8_t _dbgIsAwake= true;
	bool _sendData= false;
	uint8_t _data;

	if(true== LL_USART_IsActiveFlag_TC(USART1))
	{
		if(false== _dbgIsAwake)
		{
			_dbgIsAwake= true;
			DBG_Awake();
		}

		if(9!= cChannelInd)
		{
			_data= pcChannelMarker[cChannelInd++];
			_sendData= true;
		}
		else
		{
			switch(*cChannel)
			{
				case '0':
					if(ucDbgHead[0]!= ucDbgTail[0])
					{
						_data=  pucDbgBuf[0][ucDbgHead[0]++% DBG_CFG_BUF_SIZE];
						_sendData= true;
					}
					else if(ucDbgHead[1]!= ucDbgTail[1])
					{
						*cChannel= '1';
						cChannelInd= 0;
					}
					break;

				case '1':
					if(ucDbgHead[1]!= ucDbgTail[1])
					{
						_data=  pucDbgBuf[1][ucDbgHead[1]++% DBG_CFG_BUF_SIZE];
						_sendData= true;
					}
					else if(ucDbgHead[0]!= ucDbgTail[0])
					{
						*cChannel= '0';
						cChannelInd= 0;
					}
					break;
			}
		}

		if(true== _sendData)
		{
			if(false== _dbgIsAwake)
			{
				_dbgIsAwake= true;
				DBG_Awake();
			}
			LL_USART_TransmitData8(USART1, _data);
		}
		else
		{
			if(true== _dbgIsAwake)
			{
				_dbgIsAwake= false;
				DBG_Sleep();
			}
		}
	}
}

SYS_TaskState_t DBG_TaskState(void)
{
	if((false== LL_USART_IsActiveFlag_TC(USART1))
		|| (9!= cChannelInd)
		|| (ucDbgHead[0]!= ucDbgTail[0])
		|| (ucDbgHead[1]!= ucDbgTail[1])
		)
	{
		return RUN_TaskState;
	}

	return SLEEP_TaskState;
}
