/*
 * msg.c
 *
 *  Created on: 24 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "msg.h"

static ErrorStatus MSG_INFO_READ_ProcessTlvs(uint8_t *_TLVsBuffer, uint16_t _TLVsBufferLen, uint8_t *_respTLVsBuffer, uint16_t *_respTLVsBufferLen);

__IO static MSG_TypeDef	eMsgQueue[MSG_MAX_MSG_ARRAY];
__IO static uint16_t 	ubMsgIndex= 0;
__IO static uint8_t 	ubMsgArrayHead= 0;
__IO static uint8_t 	ubMsgArrayTail= 0;

__IO MSG_TypeDef		eCurrMsg;

uint8_t MSG_Msg_Depth(void)
{
	if(ubMsgArrayTail< ubMsgArrayHead)
	{
		return ubMsgArrayHead- ubMsgArrayTail;
	}
	else if(ubMsgArrayTail> ubMsgArrayHead)
	{
		return (MSG_MAX_MSG_ARRAY+ ubMsgArrayHead)- ubMsgArrayTail;
	}
	else
	{
		return 0;
	}
}

ErrorStatus MSG_Msg_Enqueue(MSG_TypeDef _msg)
{
	if(MSG_MAX_MSG_ARRAY> MSG_Msg_Depth())
	{
		eMsgQueue[ubMsgArrayHead]= _msg;
		ubMsgArrayHead= (ubMsgArrayHead+ 1)% MSG_MAX_MSG_ARRAY;
		return SUCCESS;
	}
	return ERROR;
}

MSG_TypeDef MSG_Msg_Dequeue(void)
{
	MSG_TypeDef _msg= {0};
	if(ubMsgArrayTail!= ubMsgArrayHead)
	{
		_msg= eMsgQueue[ubMsgArrayTail];
		ubMsgArrayTail= (ubMsgArrayTail+ 1)% MSG_MAX_MSG_ARRAY;
	}
	return _msg;
}

MSG_TypeDef MSG_Msg_Peek(void)
{
	MSG_TypeDef _msg= {0};
	if(ubMsgArrayTail!= ubMsgArrayHead)
	{
		_msg= eMsgQueue[ubMsgArrayTail];
	}

	return _msg;
}

MGT_TaskIDTypeDef MSG_Msg_TaskId_Peek(void)
{
	return eMsgQueue[ubMsgArrayTail].taskId;
}

void MSG_Init(void)
{

}

void MSG_Task(void)
{
	if(false== ((0!= MSG_Msg_Depth())&& (Msg_TaskId== MSG_Msg_TaskId_Peek())))
	{
		return;
	}
	eCurrMsg= MSG_Msg_Dequeue();

	uint8_t *_reqPtr= eCurrMsg.buffer;
	uint16_t _lenProcessed= 0;
	uint8_t _replyBuffer[256];
	uint8_t *_replyPtr= _replyBuffer;
	uint16_t _replyLen= 0;

	while(eCurrMsg.bufferLen> _lenProcessed)
	{
		uint8_t 	respBuffer[256];
		uint16_t 	respBufferLen= 0;
		ErrorStatus _status;

		switch(_reqPtr[MSG_TAG])
		{
			case FLASH_TAG:
				//_status= MSG_FLASH_ProcessTlvs(&_reqPtr[MSG_VALUE], _reqPtr[MSG_LEN], respBuffer, &respBufferLen);
				break;

			case INFO_READ_TAG:
				_status= MSG_INFO_READ_ProcessTlvs(&_reqPtr[MSG_VALUE], _reqPtr[MSG_LEN], respBuffer, &respBufferLen);
				break;

			case INFO_WRITE_TAG:
				//_status= MSG_INFO_WRITE_ProcessTlvs(&_reqPtr[MSG_VALUE], _reqPtr[MSG_LEN], respBuffer, &respBufferLen);
				break;

			case CMD_TAG:
				//_status= MSG_CMD_ProcessTlvs(&_reqPtr[MSG_VALUE], _reqPtr[MSG_LEN], respBuffer, &respBufferLen);
				break;

			default:
				_status= ERROR;
				break;
		}

		if(true== eCurrMsg.sendResponse)
		{
			uint16_t _respLen= 0;
			_replyPtr[MSG_TAG]= _reqPtr[MSG_TAG];
			_replyPtr[MSG_LEN]= respBufferLen+ 1;/*minus initial adddress*/;
			_respLen= 1+ 1+ _replyPtr[MSG_LEN];
			if(254< _respLen)/*reserve 2 bytes for crc*//*todo: clean this, this suppose to be agnostic*/
			{
				_replyPtr[MSG_LEN]= 1;
				_respLen= 1+ 1+ 1;
				_replyPtr[MSG_VALUE]= MSG_UNDEFINED_ERROR;
			}
			else
			{
				_replyPtr[MSG_VALUE]= (_status== SUCCESS)? MSG_NO_ERROR: MSG_UNDEFINED_ERROR;
				memcpy(&_replyPtr[MSG_VALUE+ 1], respBuffer, respBufferLen);
			}

			_replyLen+= _respLen;
			_replyPtr+= _replyLen;
		}

		_lenProcessed+= (1+ 1+ _reqPtr[MSG_LEN]);
		_reqPtr+= _lenProcessed;
	}

	if(true== eCurrMsg.sendResponse)
	{
		memcpy(eCurrMsg.buffer, _replyBuffer, _replyLen);
		eCurrMsg.bufferLen= _replyLen;
		eCurrMsg.taskId= eCurrMsg.responseTaskId;
		MSG_Msg_Enqueue(eCurrMsg);
	}
}

static ErrorStatus MSG_INFO_READ_ProcessTlvs(uint8_t *_TLVsBuffer, uint16_t _TLVsBufferLen, uint8_t *_respTLVsBuffer, uint16_t *_respTLVsBufferLen)
{
	TLV_Typedef  _tlv;
	TLV_Typedef  _respTlv;
	uint16_t 	 _tlvsIndex= 0;
	uint16_t     _respTlvsIndex= 0;
	ErrorStatus  _status= SUCCESS;
	char 		 *_stringLoc= NULL;

	while(_tlvsIndex< _TLVsBufferLen)
	{
		_tlv.tag= 		(_TLVsBuffer+ _tlvsIndex)[0];
		_tlv.len= 		(_TLVsBuffer+ _tlvsIndex)[1];
		_tlv.value=		(_TLVsBuffer+ _tlvsIndex)+ 2;
		_respTlv.tag= 	 (_respTLVsBuffer+ _respTlvsIndex)[0]= _tlv.tag;
		_respTlv.len= 	 (_respTLVsBuffer+ _respTlvsIndex)[1]= 0;
		_respTlv.value= (_respTLVsBuffer+ _respTlvsIndex)+ 2;

		_stringLoc= NULL;
		switch(_tlv.tag)
		{
			case INFO_FW_VERSION_TAG:
				_stringLoc= config.info.fwVersion;
				break;
			case INFO_HW_VERSION_TAG:
				_stringLoc= config.info.hwVersion;
				break;
			case INFO_CONFIG_VERSION_TAG:
				{
					memcpy(_respTlv.value, (uint8_t *)&(config.system.configVersion), 2);
					_respTlv.len= 2;
				}
				break;
			case INFO_FLASH_BANK_NO_TAG:
				{
					_respTlv.value[0]= 0;
					_respTlv.len= 1;
				}
				break;
			default:
				_status= ERROR;
				break;
		}

		if(ERROR!= _status)
		{
			_tlvsIndex+= (1+ 1+ _tlv.len);/*increment TLV buffer index*/
			if(NULL!= _stringLoc)/*there is a string response that need to be copied*/
			{
				_respTlv.len= (uint8_t)strlen(_stringLoc);
				memcpy(_respTlv.value, _stringLoc, _respTlv.len);
			}
			if(0!= _respTlv.len)/*we have response*/
			{
				(_respTLVsBuffer+ _respTlvsIndex)[1]= _respTlv.len;/*copy the len into our response TLV buffer*/
				_respTlvsIndex+= (1+ 1+ _respTlv.len);/*increment resp TLV buffer index*/
			}
		}
		else
		{
			break;/*error detected, soko madei neiiiii*/
		}
	}

	*_respTLVsBufferLen= _respTlvsIndex;
	return _status;
}

bool MSG_KeepAwake(void)
{
	if(0!= MSG_Msg_Depth())
	{
		return true;
	}
	return false;
}
