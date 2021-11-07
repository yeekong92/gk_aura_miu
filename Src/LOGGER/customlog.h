/*
 * customlog.h
 *
 *  Created on: 8 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef LOGGER_CUSTOMLOG_H_
#define LOGGER_CUSTOMLOG_H_

#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef struct
{
	uint16_t head;
	uint16_t elementCount;
	uint16_t elementMax;
	uint16_t elementSize;
	uint8_t partition;
}CUSTLOG_Instance_t;

void CUSTLOG_Init(CUSTLOG_Instance_t *_instance, uint8_t partition, uint16_t _elementSize, uint16_t _elementMax);
void CUSTLOG_Push(CUSTLOG_Instance_t *_instance, void *_element);
void* CUSTLOG_Pop(CUSTLOG_Instance_t *_instance, uint16_t _index);

#endif /* LOGGER_CUSTOMLOG_H_ */
