/*
 * diagnostic.h
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef DIAG_H_
#define DIAG_H_

#include "main.h"

/*format
 * 1) character '<'
 * 2) 2 byte Length (which value excluding 1 and 2)
 * 2) 4 byte time()
 * 3) 6 bit Diag_t (64 type)
 * 4) 10 bit task/subTaskId (1024 ids)
 * 5) to be defined according to Diag_t
 * */

typedef enum
{
	DIAG_EMERG= 0b1110000,/*system about to crash or unstable*/
	DIAG_ALERT= 0b1100000,/*something bad happened and need action immediately*/
	DIAG_CRIT= 0b1010000,/*hardware failure*/
	DIAG_ERR= 0b1000000,/*error condition by hardware drivers*/
	DIAG_WARN= 0b0110000,/*nothing serious but might indicate problem*/
	DIAG_NOTICE= 0b0100000,/*nothing serious but to report security event*/
	DIAG_INFO= 0b0010000,/*startup information of driver initialization*/
	DIAG_FLOW= 0b0000000,/*program flow*/
}Diag_t;

void DIAG_Init(void);
void DIAG_Task(void);
void DIAG_Out(Diag_t _diagType, MGT_TaskId_t _taskId, char* _msg);
void __DIAG__(uint16_t _dcode_flow, ...);
uint8_t DIAG_TaskState(void);

#endif /* DIAG_H_ */
