/*
 * diagnostic.c
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "diag.h"

__IO static uint8_t pucBuffer[DIAG_CFG_BUFFER_SIZE];
__IO static uint8_t *pBuffer;
__IO static uint8_t *pBufferMax;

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

void DIAG_Code(uint16_t _dcode)
{
	*((uint32_t *) (pBuffer))= SYS_GetTick_ms();
	*((uint16_t *) (pBuffer+ 4))= _dcode;
	pBuffer+= 6;
	config.diagnostic.rteLogHeadIndex+= 6;

	DIAG_Adjust();
}

void DIAG_Code_(uint16_t _dcode, uint32_t _value)
{
	_dcode|= 0b0100000000000000;
	*((uint32_t *) (pBuffer))= SYS_GetTick_ms();
	*((uint16_t *) (pBuffer+ 4))= _dcode;
	*((uint32_t *) (pBuffer+ 6))= _value;
	pBuffer+= 10;
	config.diagnostic.rteLogHeadIndex+= 10;

	DIAG_Adjust();
}

uint16_t DIAG_Get(uint8_t *_buffer, uint16_t _maxLen)
{
	uint32_t _availableLen= config.diagnostic.rteLogHeadIndex- config.diagnostic.rteLogTailIndex;
	if(config.diagnostic.rteLogReadIndex< config.diagnostic.rteLogTailIndex)
	{
		config.diagnostic.rteLogReadIndex= config.diagnostic.rteLogTailIndex;
	}

	if(_maxLen> _availableLen)
	{
		_maxLen= _availableLen;
	}

	uint32_t _readIndex= config.diagnostic.rteLogReadIndex%  DIAG_CFG_MAX_LOG_SIZE;
	uint32_t _lastIndex= _readIndex+ _maxLen;
	if(_lastIndex> DIAG_CFG_MAX_LOG_SIZE)
	{
		memcpy(_buffer, pucBuffer+ _readIndex, DIAG_CFG_MAX_LOG_SIZE- _readIndex);
		memcpy(_buffer+ (DIAG_CFG_MAX_LOG_SIZE- _readIndex), pucBuffer, _lastIndex- DIAG_CFG_MAX_LOG_SIZE);
	}
	else
	{
		memcpy(_buffer, pucBuffer+ _readIndex, _lastIndex);
	}

	return _maxLen;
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
						uint32_t _maxLen;
						memcpy((uint8_t *)&(_maxLen), &( _tlv->v[1]), 4);
						_tlv->rl+= DIAG_Get(_tlv->rv+ _tlv->rl, _maxLen);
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

void DIAG_Init(void)
{
	pBuffer= pucBuffer+ config.diagnostic.rteLogHeadIndex;
	pBufferMax= pucBuffer+ DIAG_CFG_BUFFER_SIZE;
}

void DIAG_Task(void)
{
	if((config.diagnostic.rteLogHeadIndex- config.diagnostic.rteLogTailIndex)>= DIAG_CFG_BUFFER_SIZE)
	{
		config.diagnostic.rteLogTailIndex= config.diagnostic.rteLogHeadIndex- DIAG_CFG_BUFFER_SIZE;
	}

	if(true== SYS_IsAwake(DIAG_TaskId))
	{
		DIAG_Code_(PERIODIC_TIMESTAMP_S_DiagDCode, SYS_GetTimestamp_s());
		SYS_Sleep(DIAG_TaskId, DIAG_PERIODIC_TIMESTAMP_INTERVAL_MS);
	}
}

uint8_t DIAG_TaskState(void)
{
	return SLEEP_TaskState;
}
