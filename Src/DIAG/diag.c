/*
 * diagnostic.c
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "diag.h"

static DIAG_t *pConfig;
__IO static uint8_t pucBuffer[DIAG_CFG_BUFFER_SIZE];
__IO static uint8_t *pBuffer;
__IO static uint8_t *pBufferMax;
QUEUE_FIFO_t eQueue;

__inline static void DIAG_Adjust(void)
{
	if(pBuffer>= pBufferMax)
	{
		uint32_t _overflowedLen= pBufferMax- pBuffer;
		memcpy(pucBuffer, pBuffer- _overflowedLen, _overflowedLen);
		pBuffer= pucBuffer+ _overflowedLen;
	}
	config.diagnostic.rteLogHeadIndex= pBuffer- pucBuffer;
}

void DIAG_Code(uint16_t _dcode, float _value)
{
//	_dcode|= 0b0100000000000000;
//	*((uint16_t *) (pBuffer))= _dcode;
//	*((uint32_t *) (pBuffer+ 2))= SYS_GetTick_s();
//	*((uint32_t *) (pBuffer+ 4))= _value;
//	pBuffer+= 10;
//	config.diagnostic.rteLogHeadIndex+= 10;
//
//	DIAG_Adjust();
	uint8_t _buf[DIAG_CFG_ENTRY_SIZE];
	*((uint16_t *)  (_buf))= _dcode;
	*((uint32_t *)  (_buf+ 2))= SYS_GetTimestamp_s();
	*((float *) 	(_buf+ 2+ 4))= _value;

	QUEUE_FIFO_Push(&eQueue, _buf);
}

uint16_t DIAG_Get(uint8_t *_buffer, uint16_t _count)
{
//	if(config.diagnostic.rteLogReadIndex< config.diagnostic.rteLogTailIndex)
//	{
//		config.diagnostic.rteLogReadIndex= config.diagnostic.rteLogTailIndex;
//	}
//
//	for(int i= config.diagnostic.rteLogReadIndex; i< config.diagnostic.rteLogHeadIndex; i++)
//	{
//
//	}
//
//	if(_maxLen<= _len)
//	{
//		_len= _maxLen;
//	}
//
//	for()
//	uint32_t _readIndex= config.diagnostic.rteLogReadIndex%  DIAG_CFG_MAX_LOG_SIZE;
//	uint32_t _lastIndex= _readIndex+ _maxLen;
//	if(_lastIndex> DIAG_CFG_MAX_LOG_SIZE)
//	{
//		memcpy(_buffer, pucBuffer+ _readIndex, DIAG_CFG_MAX_LOG_SIZE- _readIndex);
//		memcpy(_buffer+ (DIAG_CFG_MAX_LOG_SIZE- _readIndex), pucBuffer, _lastIndex- DIAG_CFG_MAX_LOG_SIZE);
//	}
//	else
//	{
//		memcpy(_buffer, pucBuffer+ _readIndex, _lastIndex);
//	}
//
//	config.diagnostic.rteLogReadIndex+= _maxLen;
//
//	return _maxLen;

	uint16_t _popped;
	for(_popped= 0; _popped< _count; _popped++)
	{
		void * _element= QUEUE_FIFO_Pop(&eQueue);
		if(NULL== _element)
		{
			break;
		}
		memcpy(_buffer+ (_popped* DIAG_CFG_ENTRY_SIZE), _element, DIAG_CFG_ENTRY_SIZE);
	}
	DBG_Print("Diag popped: %d.\r\n", _popped);
	return _popped;
}

void DIAG_Reset(void)
{
	config.diagnostic.rteLogHeadIndex= config.diagnostic.rteLogTailIndex= config.diagnostic.rteLogReadIndex= 0;
}

void DIAG_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{
		case RESET_DiagTLVTag:
			DIAG_Reset();
			break;

		case GET_LOG_DiagTLVTag:
			_tlv->rv[_tlv->rl++]= _tlv->v[0];
			switch(_tlv->v[0])
			{
				case 0:
					{
						_tlv->rl+= (DIAG_CFG_ENTRY_SIZE* DIAG_Get(_tlv->rv+ _tlv->rl, (249/ DIAG_CFG_ENTRY_SIZE)- 2));
					}
					break;
				case 1:
					break;
				default:
					_tlv->rv[0]= ERROR;
					return;
			}
			break;

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void DIAG_Init(DIAG_t *_config)
{
	pConfig= _config;

	if(ERROR== CFG_ReadSingleStruct((uint8_t *)pConfig, sizeof(DIAG_t), CFG_CONFIG_ADDRESS_DIAG))
	{
		pConfig->rteLogHeadIndex= 0;
		pConfig->rteLogTailIndex= 0;
		pConfig->rteLogReadIndex= 0;
		pConfig->rteHardfaultRebootCount= 0;
		pConfig->rteFailsafeRebootCount= 0;
		pConfig->rtePVDRebootCount= 0;
		pConfig->rteBORCount= 0;
		pConfig->rteWatchdogRebootCount= 0;
		pConfig->rteShutdownCount= 0;
		pConfig->rteRebootCount= 0;
		pConfig->rteVRefDippedCount= 0;
		pConfig->rteNbModemSelfResetCount= 0;
	}

	switch(pConfig->version)/*config migration*/
	{
		case 0x01:
		/*no break in-between*/
		default:
			pConfig->version= DIAG_CFG_VERSION;
			break;
	}

//	pBuffer= pucBuffer+ config.diagnostic.rteLogHeadIndex;
//	pBufferMax= pucBuffer+ DIAG_CFG_BUFFER_SIZE;

	QUEUE_FIFO_Init(&eQueue, pucBuffer, 10, DIAG_CFG_MAX_ENTRY);
}

void DIAG_Task(void)
{
	if((config.diagnostic.rteLogHeadIndex- config.diagnostic.rteLogTailIndex)>= DIAG_CFG_BUFFER_SIZE)
	{
		config.diagnostic.rteLogTailIndex= config.diagnostic.rteLogHeadIndex- DIAG_CFG_BUFFER_SIZE;
	}
}

uint8_t DIAG_TaskState(void)
{
	return SLEEP_TaskState;
}
