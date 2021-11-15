///*
// * diagnostic.c
// *
// *  Created on: 27 Mar 2021
// *      Author: muhammad.ahmad@georgekent.net
// */
//
//#include "common.h"
//#include "diag.h"
//#include "time.h"
//
//static uint32_t ulStartTime= 0;
//static uint32_t ulEntryCount= 0;
//static uint32_t ulEntryFloor= 0;
//static uint16_t ulBufferHead= 0;
//static uint16_t ulBufferTail= 0;
//static uint8_t pucBuffer[DIAG_CFG_BUFFER_SIZE];
//
//static bool bBufferOverflowed= false;
//static uint16_t uwReadOffset= 0;/*offset used when read is commerce from outside*/
//
//void DIAG_Entry_AppendByte(uint8_t _byte);
//void DIAG_Entry_AppendByteArray(uint8_t *_bytes, uint32_t _len);
//void DIAG_Entry_AppendUint16(uint16_t _value);
//void DIAG_Entry_AppendUint32(uint32_t _value);
//void DIAG_Entry_AppendFloat(float _value);
//void DIAG_Entry_AppendUint64(uint64_t _value);
//void DIAG_Entry_AppendTimestamp();
//void DIAG_Entry_Begin(DIAG_DiagEntry_t _msgType);
//void DIAG_Entry_End(void);
//static uint16_t DIAG_Entry_CopyBuffer(uint16_t _offset, uint8_t *_buf, uint16_t _bufLen);
//static bool DIAG_Entry_HeaderIsValid(uint16_t _offset);
//static uint16_t DIAG_Entry_GetLength(uint16_t _offset);
//static void DIAG_BufferNearFullHandler(void);
//static void DIAG_BufferOverflowHandler(void);
//static void DIAG_UnexpectedErrorHandler(DIAG_DiagErr_t _errorCode);
//
//void DIAG_Entry_AppendByte(uint8_t _byte)
//{
//	pucBuffer[ulBufferTail++% DIAG_CFG_BUFFER_SIZE]= _byte;
//
//	bBufferOverflowed= (ulBufferTail== ulBufferHead)? true: false;
//}
//
//void DIAG_Entry_AppendByteArray(uint8_t *_bytes, uint32_t _len)
//{
//	for(uint32_t i= 0; i< _len; i++)
//	{
//		DIAG_Entry_AppendByte(_bytes[i]);
//	}
//}
//
//void DIAG_Entry_AppendUint16(uint16_t _value)
//{
//	DIAG_Entry_AppendByteArray((uint8_t *)&_value, 2);
//}
//
//void DIAG_Entry_AppendUint32(uint32_t _value)
//{
//	DIAG_Entry_AppendByteArray((uint8_t *)&_value, 4);
//}
//
//void DIAG_Entry_AppendFloat(float _value)
//{
//	DIAG_Entry_AppendByteArray((uint8_t *)&_value, 4);
//}
//
//void DIAG_Entry_AppendUint64(uint64_t _value)
//{
//	DIAG_Entry_AppendByteArray((uint8_t *)&_value, 8);
//}
//
//void DIAG_Entry_AppendTimestamp()
//{
//	DIAG_Entry_AppendUint32(time(NULL));
//}
//
//void DIAG_Entry_Begin(DIAG_DiagEntry_t _msgType)
//{
//	DIAG_Entry_AppendByte((uint8_t) _msgType);
//	DIAG_Entry_AppendTimestamp();
//}
//
//void DIAG_Entry_End(void)
//{
//	ulEntryCount++;
//}
//
//static uint16_t DIAG_Entry_CopyBuffer(uint16_t _offset, uint8_t *_buf, uint16_t _bufLen)
//{
//	uint16_t _remainingBytes= DIAG_CFG_BUFFER_SIZE- _offset;
//
//	if(_bufLen> DIAG_CFG_BUFFER_SIZE)
//	{
//		_bufLen= DIAG_CFG_BUFFER_SIZE;
//	}
//
//	_remainingBytes= (_bufLen> _remainingBytes)? _remainingBytes: _bufLen;
//	memcpy(_buf, pucBuffer+ _offset, _remainingBytes);
//	memcpy(_buf+ _remainingBytes, pucBuffer+ 0, _bufLen- _remainingBytes);
//
//	return _bufLen;
//}
//
//static bool DIAG_Entry_HeaderIsValid(uint16_t _offset)
//{
//	bool _isValid= true;
//	uint8_t _header[6];
//	uint32_t _entryTime= 0;
//
//	DIAG_Entry_CopyBuffer(_offset, _header, 6);
//	switch(_header[0])
//	{
//		case TASK_FLOW_DiagEntry:
//		case TASK_ERROR_DiagEntry:
//		case TASK_INFO_DiagEntry:
//		case MCU_LPUART_TX_DiagEntry:
//		case MCU_LPUART_RX_DiagEntry:
//		case MCU_IOPIN_STATUS_DiagEntry:
//		case MCU_IRQ_DiagEntry:
//			if(MAX_TaskId<= _header[5])
//			{
//				_isValid= false;
//			}
//			break;
//
//		case BOARD_CURRENT_DiagEntry:
//			/*no meaningful 6th byte checking*/
//			break;
//
//		case SENSORS_STATUS_DiagEntry:
//			if(MAX_Sensor<= _header[5])
//			{
//				_isValid= false;
//			}
//			break;
//
//		default:
//			_isValid= false;
//			break;
//	}
//
//	memcpy(&_entryTime, _header+ 1, 4);
//	if(!((time(NULL)>= _entryTime)&& (ulStartTime<= _entryTime)))
//	{
//		_isValid= false;
//	}
//
//	return _isValid;
//}
//
//static uint16_t DIAG_Entry_GetLength(uint16_t _offset)
//{
//	uint16_t _length= 0;
//
//	switch(pucBuffer[_offset])
//	{
//		case TASK_FLOW_DiagEntry:
//			_length+= 8;
//			break;
//		case TASK_ERROR_DiagEntry:
//			_length+= 8;
//			break;
//		case TASK_INFO_DiagEntry:
//		case MCU_LPUART_TX_DiagEntry:
//		case MCU_LPUART_RX_DiagEntry:
//			{
//				uint16_t _lenOffset= (_offset+ 7)% DIAG_CFG_BUFFER_SIZE;
//				_length+= (7+ pucBuffer[_lenOffset]);
//			}
//			break;
//		case BOARD_CURRENT_DiagEntry:
//			_length+= 9;
//			break;
//		case MCU_IOPIN_STATUS_DiagEntry:
//			_length+= 9;
//			break;
//		case MCU_IRQ_DiagEntry:
//			_length+= 8;
//			break;
//		case SENSORS_STATUS_DiagEntry:
//			_length+= 10;
//			break;
//		default:
//			break;
//	}
//
//	return _length;
//}
//
//static void DIAG_BufferNearFullHandler(void)
//{
//	while(DIAG_CFG_BUFFER_LOW_THRESHOLD>= DIAG_GetIndicesDifference())
//	{
//		uint16_t _entryLen= DIAG_Entry_GetLength(pucBuffer[ulBufferTail]);
//		if(0== _entryLen)
//		{
//			DIAG_UnexpectedErrorHandler(UNEXPECTED_EMPTY_BYTES_DiagErr);
//			return;
//		}
//		ulBufferTail+= _entryLen;
//		ulBufferTail%= DIAG_CFG_BUFFER_SIZE;
//		ulEntryFloor++;
//	}
//}
//
//static void DIAG_BufferOverflowHandler(void)
//{
//	if(false== bBufferOverflowed)
//	{
//		return;
//	}
//	bBufferOverflowed= false;
//
//	/* When this handler is called, ulBufferHead had or is overcoming ulBufferTail.
//	 * This handler will set back ulBufferTail further away from ulBufferHead to have some buffer before next overflow.
//	 * The steps:
//	 * 1) offset ulBufferTail forward by DIAG_CFG_MAXIMUM_ENTRY_SIZE to have some buffer before next overflow.
//	 * 2) Adjust ulBufferTail forward byte by byte to find consecutive valid entries for validation.
//	 * 3) If failed, call DIAG_UnexpectedErrorHandler() to reset the buffer parameters.
//	 */
//
//	ulBufferTail= ulBufferHead+ DIAG_CFG_MAXIMUM_ENTRY_SIZE;
//	ulBufferTail%= DIAG_CFG_BUFFER_SIZE;
//
//	for(int i= 0; i< DIAG_CFG_MAXIMUM_ENTRY_SIZE; i++)/*we are expected to get at least one entry in DIAG_CFG_MAXIMUM_ENTRY_SIZE*/
//	{
//		uint16_t _entryOffset= ulBufferTail;
//		uint16_t _entriesFound= 0;
//
//		for(int j= 0; j< DIAG_CFG_VALIDATION_ENTRY_COUNT; j++)
//		{
//			if(true== DIAG_Entry_HeaderIsValid(_entryOffset)
//					&& (0!= DIAG_Entry_GetLength(pucBuffer[_entryOffset])))
//			{
//				_entriesFound++;
//				_entryOffset+=  DIAG_Entry_GetLength(pucBuffer[_entryOffset]);
//			}
//			else
//			{
//				break;
//			}
//
//		}
//
//		if(DIAG_CFG_VALIDATION_ENTRY_COUNT== _entriesFound)
//		{
//			return;/*succesful*/
//		}
//
//		/*check next byte for valid entry header*/
//		ulBufferTail++;
//		ulBufferTail%= DIAG_CFG_BUFFER_SIZE;
//	}
//
//	/*failed*/
//	DIAG_UnexpectedErrorHandler(FAILED_TO_VALIDATE_BUFFER_DiagErr);
//}
//
//static void DIAG_UnexpectedErrorHandler(DIAG_DiagErr_t _errorCode)
//{
//	/*reset all flags*/
//	ulStartTime= (uint32_t) time(NULL);
//	ulBufferHead= 0;
//	ulBufferTail= 0;
//
//	__DIAG_ERROR(DIAG_TaskId, (uint16_t)_errorCode);
//}
//
//uint16_t DIAG_GetHead(void)
//{
//	return ulBufferHead;
//}
//
//uint16_t DIAG_GetTail(void)
//{
//	return ulBufferTail;
//}
//
//uint16_t DIAG_GetEntryCount(void)
//{
//	return ulEntryCount- ulEntryFloor;
//}
//
//uint16_t DIAG_GetByteCount(void)
//{
//	if(ulBufferHead>= ulBufferTail)
//	{
//		return ulBufferHead- ulBufferTail;
//	}
//	else
//	{
//		return (DIAG_CFG_BUFFER_SIZE- ulBufferTail)+ ulBufferHead;
//	}
//}
//
//uint16_t DIAG_GetIndicesDifference(void)
//{
//	if(ulBufferHead>= ulBufferTail)
//	{
//		return (ulBufferHead- 0)+ (DIAG_CFG_BUFFER_SIZE- ulBufferTail);
//	}
//	else
//	{
//		return (ulBufferTail- ulBufferHead);
//	}
//}
//
//void DIAG_ClearReadOffset(void)
//{
//	uwReadOffset= ulBufferTail;
//}
//
//void DIAG_Read(uint8_t *_outBuf, uint16_t _outBufLen, uint16_t *_bytesRead, uint16_t *_entryRead)/*expensive operation*/
//{
//	uint16_t _entryCount= 0;
//	uint16_t _lengthRead= 0;
//
//	if(false== DIAG_Entry_HeaderIsValid(uwReadOffset))
//	{
//		uwReadOffset= ulBufferTail;/*the previous readOffset might have been overwritten*/
//	}
//
//	while(uwReadOffset< ulBufferHead)
//	{
//		uint16_t _entryLen= DIAG_Entry_GetLength(pucBuffer[uwReadOffset]);
//		if(0== _entryLen)
//		{
//			/*uwReadOffset still at invalid header*/
//			uwReadOffset= ulBufferTail;/*just reset uwReadOffset*/
//			break;
//		}
//		else
//		{
//			if((_lengthRead+ _entryLen)<= _outBufLen)
//			{
//				DIAG_Entry_CopyBuffer(uwReadOffset, _outBuf+ _lengthRead, _entryLen);
//				_lengthRead+= _entryLen;
//				uwReadOffset+= _entryLen;
//				_entryCount++;
//			}
//			else
//			{
//				break;
//			}
//		}
//	}
//
//	*_bytesRead= _lengthRead;
//	*_entryRead= _entryCount;
//}
//
////void DIAG_Out(Diag_t _diagType, SYS_TaskId_t _taskId, char* _msg)
////{
//////	uint32_t _tick= SYS_GetTick();
//////
//////	DBG_PrintByte('-');
//////	DBG_PrintByte(_tick>> 24);
//////	DBG_PrintByte(_tick>> 16);
//////	DBG_PrintByte(_tick>> 8);
//////	DBG_PrintByte(_tick);
//////	DBG_PrintByte(_diagType| _taskId);
////}
//
//void __DIAG_FLOW(SYS_TaskId_t _taskId, uint16_t _flowCode)
//{
//	DIAG_Entry_Begin(TASK_FLOW_DiagEntry);
//	DIAG_Entry_AppendByte((uint8_t) _taskId);
//	DIAG_Entry_AppendUint16(_flowCode);
//	DIAG_Entry_End();
//}
//
//void __DIAG_ERROR(SYS_TaskId_t _taskId, uint16_t _errorCode)
//{
//	DIAG_Entry_Begin(TASK_ERROR_DiagEntry);
//	DIAG_Entry_AppendByte((uint8_t) _taskId);
//	DIAG_Entry_AppendUint16(_errorCode);
//	DIAG_Entry_End();
//}
//
//void DIAG_Init(void)
//{
////	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
////	PWR_BackupAccessCmd(ENABLE);
//
//	//TODO:read RCC_CSR to check for BOR, PVD etc
//
//	if(0== ulBufferHead)
//	{
//		ulStartTime= (uint32_t) time(NULL);
//	}
//}
//
//void DIAG_Task(void)
//{
//	DIAG_BufferNearFullHandler();
//	DIAG_BufferOverflowHandler();
//}
//
//uint8_t DIAG_TaskState(void)
//{
//	return SLEEP_TaskState;
//}
