/*
 * bc66.c
 *
 *  Created on: 30 Mar 2020
 *      Author: muhammad.ahmad@georgekent.net
 */
#include <string.h>
#include <stdbool.h>

#include "rtc.h"
#include "bc66.h"
#include "ioctrl.h"
#include "dbg.h"

__IO static bool bTxInProgress= false;
__IO static uint32_t uwTimeoutValue= 0;

__IO static char 		pcReplyMsg	[BC66_MAX_REPLY_MSG_ARRAY][BC66_MAX_REPLY_MSG_LEN];
__IO static char 		pcURCMsg	[BC66_MAX_URC_MSG_ARRAY  ][BC66_MAX_URC_MSG_LEN  ];
__IO static uint8_t	ucCurrByte;
__IO static uint8_t	ucPrevByte= 0;
__IO static bool   	ubIsURCMsg= false;
__IO static uint16_t 	ubReplyMsgIndex= 0;
__IO static uint8_t 	ubReplyArrayHead= 0;
__IO static uint8_t 	ubReplyArrayTail= 0;
__IO static uint16_t 	ubURCMsgIndex= 0;
__IO static uint8_t 	ubURCArrayHead= 0;
__IO static uint8_t 	ubURCArrayTail= 0;

static BC66_Job_TypeDef eBC66Job = {
		.status= BC66_STATUS_SUCCESS,
		.state= BC66_STATE_IDLE,
		.txString= NULL,
		.expectedRxCnt= 0,
		.expectedRx= NULL,
		.timeout= 0,
		.noOfRetry= 0,
		.rxBuffer= NULL,
};

void BC66_Init(void)
{
	LL_LPUART_InitTypeDef LPUART_InitStruct;
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	IOCTRL_RadioPower_Init(false);
	IOCTRL_RadioPowerSignal_Init(false);
	IOCTRL_RadioReset_Init(false);
	IOCTRL_RadioPSM_Init(false);

	/*todo: remove turn off sara-n2*/
	/*TEMPORARY TO TYURN OFF SARA-N2*/
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	LL_GPIO_ResetOutputPin(GPIOB, PWR_EN_RADIO_Pin);
	GPIO_InitStruct.Pin = PWR_EN_RADIO_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	/* pulled high by Sara N2, active low */
	LL_GPIO_SetOutputPin(GPIOB, NB_IOT_RESET_Pin);/* to place the open drain output to open */
	GPIO_InitStruct.Pin = NB_IOT_RESET_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;/*changed in new board*/
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	/*END TEMPORARY TO TYURN OFF SARA-N2*/


	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	/**LPUART1 GPIO Configuration
	PA2     ------> LPUART1_TX
	PA3     ------> LPUART1_RX
	*/
	GPIO_InitStruct.Pin = LPUART_TX_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = LPUART_RX_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*
	DMA
	*/
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA2);

    NVIC_SetPriority(DMA2_Channel6_IRQn, MGT_CFG_NBIOT_PRIORITY);
    NVIC_EnableIRQ(DMA2_Channel6_IRQn);

	/* LPUART1_TX DMA Init */
	LL_DMA_SetPeriphRequest(DMA2, LL_DMA_CHANNEL_6, LL_DMA_REQUEST_4);
    LL_DMA_SetPeriphAddress(DMA2, LL_DMA_CHANNEL_6, (uint32_t)&LPUART1->TDR);
	LL_DMA_ConfigTransfer(DMA2, LL_DMA_CHANNEL_6, 	LL_DMA_DIRECTION_MEMORY_TO_PERIPH/*Direction*/ |
													LL_DMA_MODE_NORMAL/*Mode*/                   |
													LL_DMA_PERIPH_NOINCREMENT/*PeriphOrM2MSrcIncMode*/  |
													LL_DMA_MEMORY_INCREMENT/*MemoryOrM2MDstIncMode*/  |
													LL_DMA_PDATAALIGN_BYTE/*PeriphOrM2MSrcDataSize*/ |
													LL_DMA_MDATAALIGN_BYTE/*MemoryOrM2MDstDataSize*/ |
													LL_DMA_PRIORITY_LOW/*DMA_InitStruct->Priority*/);
	LL_DMA_EnableIT_TC(DMA2, LL_DMA_CHANNEL_6);

	/*
	LPUART
	*/
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPUART1);

    NVIC_SetPriority(LPUART1_IRQn, MGT_CFG_NBIOT_PRIORITY);
    NVIC_EnableIRQ(LPUART1_IRQn);

	LPUART_InitStruct.BaudRate = 115200;
	LPUART_InitStruct.DataWidth = LL_LPUART_DATAWIDTH_8B;
	LPUART_InitStruct.StopBits = LL_LPUART_STOPBITS_1;
	LPUART_InitStruct.Parity = LL_LPUART_PARITY_NONE;
	LPUART_InitStruct.TransferDirection = LL_LPUART_DIRECTION_TX_RX;
	LPUART_InitStruct.HardwareFlowControl = LL_LPUART_HWCONTROL_NONE;
	LL_LPUART_Init(LPUART1, &LPUART_InitStruct);

	LL_LPUART_EnableDMAReq_TX(LPUART1);/*send using dma*/
	LL_LPUART_EnableIT_RXNE(LPUART1);/*receive using isr*/
	LL_LPUART_Enable(LPUART1);

    LL_LPUART_SetWKUPType(LPUART1, LL_LPUART_WAKEUP_ON_RXNE);/*wakeup on receive complete byte*/
    while(0== LL_LPUART_IsActiveFlag_REACK(LPUART1))/* wait receive enable acknowledge, to make sure receiver is ready before entering stop mode*/
    {

    }

#ifndef LPUART_USE_HSI /*hsi no need to turn on during sleep*/
    SET_BIT(LPUART1->CR3, USART_CR3_UCESM);/*enable clock in stop mode to be able to use lpuart to wake up from stop mode. refer datasheet*/
#endif
    LL_LPUART_EnableInStopMode(LPUART1);/*enable lpuart in stop mode to be able to wake up cpu*/
}

void BC66_InitBaudrate(uint32_t _baudrate)
{
	LL_LPUART_InitTypeDef LPUART_InitStruct;

	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPUART1);

    NVIC_SetPriority(LPUART1_IRQn, MGT_CFG_NBIOT_PRIORITY);
    NVIC_EnableIRQ(LPUART1_IRQn);

	LPUART_InitStruct.BaudRate = _baudrate;
	LPUART_InitStruct.DataWidth = LL_LPUART_DATAWIDTH_8B;
	LPUART_InitStruct.StopBits = LL_LPUART_STOPBITS_1;
	LPUART_InitStruct.Parity = LL_LPUART_PARITY_NONE;
	LPUART_InitStruct.TransferDirection = LL_LPUART_DIRECTION_TX_RX;
	LPUART_InitStruct.HardwareFlowControl = LL_LPUART_HWCONTROL_NONE;
	LL_LPUART_DeInit(LPUART1);
	LL_LPUART_Init(LPUART1, &LPUART_InitStruct);

	LL_LPUART_EnableDMAReq_TX(LPUART1);/*send using dma*/
	LL_LPUART_EnableIT_RXNE(LPUART1);/*receive using isr*/
	LL_LPUART_Enable(LPUART1);

    LL_LPUART_SetWKUPType(LPUART1, LL_LPUART_WAKEUP_ON_RXNE);/*wakeup on receive complete byte*/
    while(0== LL_LPUART_IsActiveFlag_REACK(LPUART1))/* wait receive enable acknowledge, to make sure receiver is ready before entering stop mode*/
    {

    }

#ifndef LPUART_USE_HSI /*hsi no need to turn on during sleep*/
    SET_BIT(LPUART1->CR3, USART_CR3_UCESM);/*enable clock in stop mode to be able to use lpuart to wake up from stop mode. refer datasheet*/
#endif
    LL_LPUART_EnableInStopMode(LPUART1);/*enable lpuart in stop mode to be able to wake up cpu*/
}

void BC66_SetRxTxPinOD(bool _set)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);

	/**LPUART1 GPIO Configuration
	PA2     ------> LPUART1_TX
	PB10    ------> LPUART1_RX
	*/

	if(true== _set)
	{
		GPIO_InitStruct.Pin = LPUART_TX_Pin;
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
		LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = LPUART_RX_Pin;
		LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	}
	else
	{
		GPIO_InitStruct.Pin = LPUART_TX_Pin;
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
		LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = LPUART_RX_Pin;
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
		GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = LL_GPIO_AF_8;
		LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	}
}

void BC66_PowerPin(uint8_t _state)
{
	if(0== _state)
	{
		IOCTRL_RadioPower_Enable(false);
	}
	else
	{
		IOCTRL_RadioPower_Enable(true);
	}
}

void BC66_PowerSignalPin(uint8_t _state)
{
	if(0== _state)
	{
		IOCTRL_RadioPowerSignal_Enable(false);
	}
	else
	{
		IOCTRL_RadioPowerSignal_Enable(true);
	}
}

void BC66_ResetPin(uint8_t _state)
{
	if(0== _state)
	{
		IOCTRL_RadioReset_Enable(false);
	}
	else
	{
		IOCTRL_RadioReset_Enable(true);
	}
}

void BC66_PSMPin(uint8_t _state)
{
	if(0== _state)
	{
		IOCTRL_RadioPSM_Enable(false);
	}
	else
	{
		IOCTRL_RadioPSM_Enable(true);
	}
}

void BC66_PowerUp(void)
{
	BC66_PowerSignalPin(1);
	LL_mDelay(500);/*500ms atleast*/
	BC66_PowerSignalPin(0);
}

void BC66_Reset(void)
{
	BC66_ResetPin(1);
	LL_mDelay(50);/*50ms atleast*/
	BC66_ResetPin(0);
}

void BC66_ExitPSM(void)
{
	BC66_PSMPin(1);
	LL_mDelay(4);/*4ms atleast*/
	BC66_PSMPin(0);
}

ErrorStatus BC66_Tx(__IO char* _string)
{
	//if(RESET== BC66_IsTxInProgress())
	{
		uint16_t _len= strlen((char *)_string);
		bTxInProgress= true;

		LL_DMA_SetMemoryAddress(DMA2, LL_DMA_CHANNEL_6, (uint32_t )_string);
		LL_DMA_SetDataLength(DMA2, LL_DMA_CHANNEL_6, _len);
		LL_DMA_EnableChannel(DMA2, LL_DMA_CHANNEL_6);

#if  ENABLE_DEBUG_PRINTF == 1
			for(int i= 0; i< _len; i++)
			{
				pucDbgBuf[ucDbgTail++% DEBUG_IF_BUF_SIZE]= _string[i];
				//ucDbgTail++;
			}
#endif

		return SUCCESS;
	}
//	else
//		return ERROR;
}

void BC66_TxCpltCallback(void)
{
	if(true== bTxInProgress)
	{
		bTxInProgress= false;
	}
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_7);
}

bool BC66_IsTxInProgress(void)
{
	return ((false== LL_LPUART_IsActiveFlag_TC(LPUART1))|| bTxInProgress);/*just because dma complete, doesnt mean uart tx is complete.*/
}

void BC66_SetTimeout(uint16_t _seconds)
{
	if(0!= _seconds)
	{
//		uwTimeoutValue= RTC_GetSecondsTick()+ _seconds;
//		RTC_RequestSecondsTick(_seconds);
	}
}

bool BC66_IsTimeout(void)
{
//	if(uwTimeoutValue<= RTC_GetSecondsTick())
//	{
//		return true;
//	}

	return false;
}

ErrorStatus BC66_PrepareRx(void)
{
	LL_LPUART_RequestRxDataFlush(LPUART1);

	ucPrevByte= 0;
	ubIsURCMsg= false;
	ubReplyMsgIndex= 0;
	ubReplyArrayHead= 0;
	ubURCMsgIndex= 0;
	ubURCArrayHead= 0;
	ubReplyArrayTail= 0;
	ubURCArrayTail= 0;
	return SUCCESS;
}

void BC66_RxCpltCallback(void) /*long isr to be moved to a task in freertos*/
{
//#ifdef NBIOT
	ucCurrByte= LL_LPUART_ReceiveData8(LPUART1);

//#if  ENABLE_DEBUG_PRINTF == 1
	DBG_PrintByte( ucCurrByte);
//#endif

	if(((true!= ubIsURCMsg)&& (ubReplyMsgIndex== 0))&&
			((ucCurrByte== '\r')|| (ucCurrByte== '\n'))) /* "/r/n" at the start of message */
	{
		/*do nothing as we don't want to store this*/
	}
	else if((ucPrevByte== '\r')&& (ucCurrByte== '\n')) /* "/r/n" at the end of message */
	{
		if(true== ubIsURCMsg)
		{
			pcURCMsg[ubURCArrayHead][ubURCMsgIndex-1]= '\0'; /*replace \r with \0 - terminate string*/
			/*change buffer for next message to arrive:*/
			ubURCMsgIndex= 0;
			ubURCArrayHead= (ubURCArrayHead+ 1)% BC66_MAX_URC_MSG_ARRAY;

			ubIsURCMsg= false;
		}
		else
		{
			pcReplyMsg[ubReplyArrayHead][ubReplyMsgIndex-1]= '\0';/*replace \r with \0 - terminate string*/
			/*change buffer for next message to arrive:*/
			ubReplyMsgIndex= 0;
			ubReplyArrayHead= (ubReplyArrayHead+ 1)% BC66_MAX_REPLY_MSG_ARRAY;
		}
		//TODO check overrun
	}
	else
	{
//#ifdef QUECTEL_BC66_TEST
		if(ucCurrByte== '+')
		{
			ubIsURCMsg= true;
		}
//#else
//		if((ucCurrByte== '+')/*urc message marker*/|| (ucCurrByte== 'N')/*risky handling, we want to capture that fucking big neustats data as urc*/)
//		{
//			ubIsURCMsg= true;
//		}
//#endif

		if(true== ubIsURCMsg)
		{
			if((ucCurrByte== '"')|| (ucCurrByte== ' '))/*ignore space & " characters*/
			{
				/*do nothing as we don't want to store this*/
			}
			else if(ubURCMsgIndex< BC66_MAX_URC_MSG_LEN)/*truncate long messages.*/
			{
				pcURCMsg[ubURCArrayHead][ubURCMsgIndex++]= ucCurrByte;
			}
		}
		else
		{
			if(ubReplyMsgIndex< BC66_MAX_REPLY_MSG_LEN)/*truncate long messages.*/
			{
				pcReplyMsg[ubReplyArrayHead][ubReplyMsgIndex++]= ucCurrByte;
			}
		}
	}

	ucPrevByte= ucCurrByte;
//#endif
}

uint8_t BC66_ReplyMsg_Depth(void)
{
	if(ubReplyArrayTail< ubReplyArrayHead)
	{
		return ubReplyArrayHead- ubReplyArrayTail;
	}
	else if(ubReplyArrayTail> ubReplyArrayHead)
	{
		return (BC66_MAX_REPLY_MSG_ARRAY+ ubReplyArrayHead)- ubReplyArrayTail;
	}
	else
	{
		return 0;
	}
}

char* BC66_ReplyMsg_Dequeue(void)
{
	char* _msg= NULL;
	if(ubReplyArrayTail!= ubReplyArrayHead)
	{
		_msg= (char *)pcReplyMsg[ubReplyArrayTail];
		ubReplyArrayTail= (ubReplyArrayTail+ 1)% BC66_MAX_REPLY_MSG_ARRAY;
	}

	return _msg;
}

char* BC66_ReplyMsg_Peek(void)
{
	char* _msg= NULL;
	if(ubReplyArrayTail!= ubReplyArrayHead)
	{
		_msg= (char *)pcReplyMsg[ubReplyArrayTail];
	}

	return _msg;
}

uint8_t BC66_URCMsg_Depth(void)
{
	if(ubURCArrayTail< ubURCArrayHead)
	{
		return ubURCArrayHead- ubURCArrayTail;
	}
	else if(ubURCArrayTail> ubURCArrayHead)
	{
		return (BC66_MAX_URC_MSG_ARRAY+ ubURCArrayHead)- ubURCArrayTail;
	}
	else
	{
		return 0;
	}
}

char* BC66_URCMsg_Dequeue(void)
{
	char* _msg= NULL;
	if(ubURCArrayTail!= ubURCArrayHead)
	{
		_msg= (char *)pcURCMsg[ubURCArrayTail];
		ubURCArrayTail= (ubURCArrayTail+ 1)% BC66_MAX_URC_MSG_ARRAY;
	}

	return _msg;
}

char* BC66_URCMsg_Peek(void)
{
	char* _msg= NULL;
	if(ubURCArrayTail!= ubURCArrayHead)
	{
		_msg= (char *)pcURCMsg[ubURCArrayTail];
	}

	return _msg;
}

void BC66_Job(void)
{
	switch(eBC66Job.state)
	{
		case BC66_STATE_IDLE:
			while(BC66_ReplyMsg_Dequeue()){}//empty queue/*need to empty queue to go to sleep*/
			break;

		case BC66_STATE_PREPARING:
			eBC66Job.status= BC66_STATUS_BUSY;
			BC66_SetTimeout(eBC66Job.timeout);
			if(NULL!= eBC66Job.txString)
			{
				//LL_mDelay(20);/*sara-n2 good practice at least 20ms before transmission*/
				BC66_Tx(eBC66Job.txString);
			}
			eBC66Job.state= BC66_STATE_TRANSMITTING;
			break;

		case BC66_STATE_TRANSMITTING:
			if(false== BC66_IsTxInProgress())
			{
				//LL_mDelay(20);/*sleep inhibition to avoid cmeerror*/
				eBC66Job.state= BC66_STATE_RECEIVING;
			}
			else if(true== BC66_IsTimeout())
			{
				if(0!= eBC66Job.noOfRetry)
				{
					eBC66Job.noOfRetry--;
					eBC66Job.state= BC66_STATE_PREPARING;
					break;
				}
				else
				{
					eBC66Job.status= BC66_STATUS_TX_TIMEOUT;
					eBC66Job.state= BC66_STATE_IDLE;
				}
			}
			break;

		case BC66_STATE_RECEIVING:
			if(eBC66Job.expectedRxCnt<= BC66_ReplyMsg_Depth())
			{
				for(int i= 0; i< eBC66Job.expectedRxCnt; i++)
				{
					if(BC66_STATUS_RESPONSE_ERROR!= eBC66Job.status)/*if previous reply is error, we just dequeue all remaining*/
					{
						if(NULL!= eBC66Job.expectedRx[i])/*if no string to be compared we dont check the result*/
						{
							if(0== strstr(BC66_ReplyMsg_Peek(), eBC66Job.expectedRx[i]))
							{
								eBC66Job.status= BC66_STATUS_RESPONSE_ERROR;
							}
						}
						else if(NULL!= eBC66Job.rxBuffer)/*if rxbuffer provided we copy the result*/
						{
							char *_rxString=  BC66_ReplyMsg_Peek();
							memcpy(eBC66Job.rxBuffer, _rxString, strlen(_rxString));
						}
					}
					(void *)BC66_ReplyMsg_Dequeue();
				}

				if(BC66_STATUS_RESPONSE_ERROR!= eBC66Job.status)
				{
					eBC66Job.status= BC66_STATUS_SUCCESS;
				}
				eBC66Job.state= BC66_STATE_IDLE;
			}
			else if((true== BC66_IsTimeout())
					||((0!= BC66_URCMsg_Depth())&& (NULL!= strstr(BC66_URCMsg_Peek(), "+CMEERROR"))))/* CME ERROR might indicate unrecognizeable command, which could be noise*/
			{
				if(0!= eBC66Job.noOfRetry)
				{
					eBC66Job.noOfRetry--;
					eBC66Job.state= BC66_STATE_PREPARING;
					break;
				}
				else
				{
					eBC66Job.status= BC66_STATUS_RESPONSE_TIMEOUT;
					eBC66Job.state= BC66_STATE_IDLE;
				}
			}
			break;

		default:
			//TODO: MGT_FailsaveReboot();
			break;
	}
}

void BC66_TxRxJob(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry)
{
	eBC66Job.state= BC66_STATE_PREPARING;
	eBC66Job.txString=  (char *)_txString;
	eBC66Job.expectedRxCnt= _expectedRxCnt;
	eBC66Job.expectedRx= _expectedRx;
	eBC66Job.timeout= _timeout;
	eBC66Job.noOfRetry= _noOfRetry;
	eBC66Job.rxBuffer= NULL;
}

void BC66_TxRxJob2(__IO char *_txString, uint8_t _expectedRxCnt,  const char **_expectedRx, uint16_t _timeout, uint8_t _noOfRetry, char* _rxBuffer)
{
	eBC66Job.state= BC66_STATE_PREPARING;
	eBC66Job.txString=  (char *)_txString;
	eBC66Job.expectedRxCnt= _expectedRxCnt;
	eBC66Job.expectedRx= _expectedRx;
	eBC66Job.timeout= _timeout;
	eBC66Job.noOfRetry= _noOfRetry;
	eBC66Job.rxBuffer= _rxBuffer;
}

void BC66_ResetJob(void)
{
	eBC66Job.state= BC66_STATE_PREPARING;
	eBC66Job.status= BC66_STATUS_RESPONSE_ERROR;/*BC66_STATUS_SUCCESS;*/
}

bool BC66_IsIdle(void)
{
	return (BC66_STATE_IDLE== eBC66Job.state);
}

BC66_Job_Status BC66_GetJobStatus(void)
{
	return eBC66Job.status;
}

uint8_t BC66_GetJobState(void)
{
	if(BC66_STATE_PREPARING!= eBC66Job.state)
	{
		return 0;
	}
	return 1;
}



