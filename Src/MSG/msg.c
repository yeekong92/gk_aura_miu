/*
 * msg.c
 *
 *  Created on: 24 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "msg.h"

static ErrorStatus MSG_ProcessTlvs(uint8_t *_TLVsBuffer, uint16_t _TLVsBufferLen, uint8_t *_respTLVsBuffer, uint16_t *_respTLVsBufferLen);

__IO static MSG_t	eMsgQueue[MSG_MAX_MSG_ARRAY];
__IO static uint16_t 	ubMsgIndex= 0;
__IO static uint8_t 	ubMsgArrayHead= 0;
__IO static uint8_t 	ubMsgArrayTail= 0;

__IO MSG_t		eCurrMsg;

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

ErrorStatus MSG_Msg_Enqueue(MSG_t _msg)
{
	if(MSG_MAX_MSG_ARRAY> MSG_Msg_Depth())
	{
		eMsgQueue[ubMsgArrayHead]= _msg;
		ubMsgArrayHead= (ubMsgArrayHead+ 1)% MSG_MAX_MSG_ARRAY;
		//DBG_Print("MSG> ubMsgArrayHead: %d ubMsgArrayTail: %d \r\n", ubMsgArrayHead, ubMsgArrayTail);
		return SUCCESS;
	}
	return ERROR;
}

MSG_t MSG_Msg_Dequeue(void)
{
	MSG_t _msg= {0};
	if(ubMsgArrayTail!= ubMsgArrayHead)
	{
		_msg= eMsgQueue[ubMsgArrayTail];
		ubMsgArrayTail= (ubMsgArrayTail+ 1)% MSG_MAX_MSG_ARRAY;
	}
	return _msg;
}

MSG_t MSG_Msg_Peek(void)
{
	MSG_t _msg= {0};
	if(ubMsgArrayTail!= ubMsgArrayHead)
	{
		_msg= eMsgQueue[ubMsgArrayTail];
	}

	return _msg;
}

SYS_TaskId_t MSG_Msg_TaskId_Peek(void)
{
	return eMsgQueue[ubMsgArrayTail].taskId;
}

void MSG_Init(void)
{

}

void MSG_Task(void)
{
	if(false== ((0!= MSG_Msg_Depth())&& (MSG_TaskId== MSG_Msg_TaskId_Peek())))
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

		_status= MSG_ProcessTlvs(&_reqPtr[MSG_TAG], _reqPtr[MSG_LEN], respBuffer, &respBufferLen);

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

static ErrorStatus MSG_ProcessTlvs(uint8_t *_TLVsBuffer, uint16_t _TLVsBufferLen, uint8_t *_respTLVsBuffer, uint16_t *_respTLVsBufferLen)
{
	TLV_Typedef  _tlv;
	TLV_Typedef  _respTlv;
	uint16_t 	 _tlvsIndex= 0;
	uint16_t     _respTlvsIndex= 0;
	uint16_t	 _subTag;
	ErrorStatus  _status= SUCCESS;
	char 		 *_stringLoc= NULL;

	while(_tlvsIndex< _TLVsBufferLen)
	{
		_tlv.tag= 		(MSG_TLVTag_t)(_TLVsBuffer+ _tlvsIndex)[0];
		_tlv.len= 		(_TLVsBuffer+ _tlvsIndex)[1];
		_tlv.value=		(_TLVsBuffer+ _tlvsIndex)+ 2;
		_respTlv.tag= 	(_respTLVsBuffer+ _respTlvsIndex)[0]= _tlv.tag;
		_respTlv.len= 	(_respTLVsBuffer+ _respTlvsIndex)[1]= 0;
		_respTlv.value= (_respTLVsBuffer+ _respTlvsIndex)+ 2;

		/*_subTag comprises of TLV length + subtag, thus we can check length and subtag simultaneously*/
		_subTag= MAKEWORD(_tlv.len, _tlv.value[0]);
		_stringLoc= NULL;

		switch(_tlv.tag)
		{
			case SYS_TLVTag:
				if((0x01== _tlv.len)&& (MAX_SysRequest> _tlv.value[0]))
				{
					SYS_Request(0x00FF& _subTag);
				}
				else
				{
					_status= ERROR;
				}
				break;
			case INFO_TLVTag:
				break;
			case LOG_TLVTag:
				break;
			case NBIOT_TLVTag:
				switch(_subTag)
				{
					case 0x0100:/*get nbiot general info*/
						_respTlv.len= 0;
						memcpy(_respTlv.value+ _respTlv.len, sBC66Link.BC66Version, strlen((char *)sBC66Link.BC66Version));_respTlv.len+= strlen((char *)sBC66Link.BC66Version);
						_respTlv.value[_respTlv.len++]= 0;
						memcpy(_respTlv.value+ _respTlv.len, config.nbiot.imei, 	strlen(config.nbiot.imei));_respTlv.len+= strlen(config.nbiot.imei);
						_respTlv.value[_respTlv.len++]= 0;
						memcpy(_respTlv.value+ _respTlv.len, config.nbiot.iccid, 	strlen(config.nbiot.iccid));_respTlv.len+= strlen(config.nbiot.iccid);
						_respTlv.value[_respTlv.len++]= 0;
						_respTlv.value[_respTlv.len++]= sBC66Link.state;
						_respTlv.value[_respTlv.len++]= IOCTRL_SIM_Detected();
						_respTlv.value[_respTlv.len++]= sBC66Link.status.isConnected;
						_respTlv.value[_respTlv.len++]= sBC66Link.status.inPSM;
						_respTlv.value[_respTlv.len++]= (GKCOAP_Register_Completed()|| LWM2M_IsRegistered())? true: false;
						break;
					case 0x0201:/*modem mode*/
						config.nbiot.modemMode= (NBIOT_ModemMode_t)_tlv.value[1];
						CFG_Store(&config);
						SYS_Request(SOFT_REBOOT_SysRequest);
						break;
					case 0x0702:/*modem signalling mode*/
						{
							uint32_t _channel;
							memcpy(&_channel, &_tlv.value[2], 4);
							BC66LINK_TestMode(_tlv.value[1], _channel, _tlv.value[6]);
						}
						break;
					default:
						_status= ERROR;
						break;
				}
				break;
			case PULSECNTR_TLVTag:
				break;
			case SENSORS_TLVTag:
				switch(_subTag)
				{
					case 0x0100:/*get all sensors value*/
						for(int i= 0; i< MAX_Sensor; i++)
						{
							float _value= SENSOR_GetValue(i);
							memcpy(_respTlv.value+ (i* 4), (uint8_t *)&_value, 4);
						}
						_respTlv.len= (4* MAX_Sensor);
						break;
					default:
						_status= ERROR;
						break;
				}
				break;
			case ALARM_TLVTag:
				break;
			case DIAGNOSTIC_TLVTag:
				break;
			case FAILSAFE_TLVTag:
				break;
			case CFG_TLVTag:
				if((1== _tlv.len)&& (0== _tlv.value[0]))/*read length command*/
				{
					uint16_t _length= sizeof(Config_t);

					memcpy(_respTlv.value+ 0, &_length, 2);
					_respTlv.len= 2;
				}
				else if((5== _tlv.len)&& (1== _tlv.value[0]))/*read command*/
				{
					uint16_t _offset;
					uint16_t _length;

					memcpy(&_offset, &_tlv.value[1], 2);
					memcpy(&_length, &_tlv.value[3], 2);

					memcpy(_respTlv.value+ 0, ((uint8_t *)&config)+ _offset, _length);
					_respTlv.len= _length;
				}
				else if((5< _tlv.len)&& (2== _tlv.value[0]))/*write command*/
				{
					uint16_t _offset;
					uint16_t _length;

					memcpy(&_offset, &_tlv.value[1], 2);
					memcpy(&_length, &_tlv.value[3], 2);

					if((_tlv.len- 5)!= _length)
					{
						_status= ERROR;
						break;
					}

					memcpy(((uint8_t *)&config)+ _offset, _tlv.value+ 5, _length);
					_respTlv.len= _length;
				}
				else
				{
					_status= ERROR;
				}
				break;
			case DEVELOPER_TLVTag:
				break;
			case PRODUCTION_TLVTag:
				break;
//			case AURA_TAG_NBIOT_TESTMODE:
//				if(7== _tlv.len)
//				{
//					if(0== _tlv.value[0])/*read*/
//					{
//						_status= ERROR;
//					}
//					else if(1== _tlv.value[0])/*write*/
//					{
//						uint32_t _channel;
//
//						memcpy(&_channel, &_tlv.value[2], 4);
//						BC66LINK_TestMode(_tlv.value[1], _channel, _tlv.value[6]);
//					}
//					else
//					{
//						_status= ERROR;
//					}
//				}
//				else
//				{
//					_status= ERROR;
//				}
//				break;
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

uint8_t MSG_TaskState(void)
{
	if(0!= MSG_Msg_Depth())
	{
		return true;
	}
	return false;
}
