/*
 * diagnostic.c
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "diag.h"

void DIAG_Init(void)
{

}

void DIAG_Task(void)
{

}

void DIAG_Out(Diag_t _diagType, MGT_TaskId_t _taskId, char* _msg)
{
//	uint32_t _tick= MGT_GetTick();
//
//	DBG_PrintByte('-');
//	DBG_PrintByte(_tick>> 24);
//	DBG_PrintByte(_tick>> 16);
//	DBG_PrintByte(_tick>> 8);
//	DBG_PrintByte(_tick);
//	DBG_PrintByte(_diagType| _taskId);
}

void __DIAG__(uint16_t _dcode_flow, ...)
{
//	uint32_t _tick= MGT_GetTick();
//
//	DBG_PrintByte('>');
//	DBG_PrintByte(_tick>> 24);
//	DBG_PrintByte(_tick>> 16);
//	DBG_PrintByte(_tick>> 8);
//	DBG_PrintByte(_tick);
//	DBG_PrintByte(_dcode_flow>> 8);
//	DBG_PrintByte(_dcode_flow);
}

uint8_t DIAG_TaskState(void)
{
	return TaskStateSleep;
}
