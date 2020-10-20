/*
 * eeprom.h
 *
 *  Created on: 14 May 2018
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef METER_LOG_EEPROM_H_
#define METER_LOG_EEPROM_H_

#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "main.h"

/*NOTE: Bare in mind our strategy of implementing eeprom is to write page by page basis, cos page write(256 bytes) is equal to byte write which is 5ms.
 * Thus, before writing to eeprom, the logger(both Meter/Radio logs) has to accumulate 256 bytes in RAM first.
 * As a result, log size has to be divisible by 256(1, 2, 4, 8, 16, 32, 64, 128, 256)*/

//#define EEPROM_SIZE				(0x0001FFFF+ 1)
#define EEPROM_PAGE_SIZE		(0xFF+ 1)

#define EEPROM_PARTITION_NONE_START_ADDR	(0x00000000)
#define EEPROM_PARTITION_NONE_LAST_ADDR		(0x0001FFFF)
#define EEPROM_PARTITION_NONE_SIZE			((EEPROM_PARTITION_NONE_LAST_ADDR- EEPROM_PARTITION_NONE_START_ADDR)+ 1)

#define EEPROM_PARTITION_1_START_ADDR		(0x00000000)
#define EEPROM_PARTITION_1_LAST_ADDR		(0x0000FFFF)
#define EEPROM_PARTITION_1_SIZE				((EEPROM_PARTITION_1_LAST_ADDR- EEPROM_PARTITION_1_START_ADDR)+ 1)

#define EEPROM_PARTITION_2_START_ADDR		(0x00010000)
#define EEPROM_PARTITION_2_LAST_ADDR		(0x0001FFFF)
#define EEPROM_PARTITION_2_SIZE				((EEPROM_PARTITION_2_LAST_ADDR- EEPROM_PARTITION_2_START_ADDR)+ 1)

/* EEPROM SPI commands */
#define EEPROM_CMD_WREN			0x06    /*Write Enable*/
#define EEPROM_CMD_WRDI    		0x04    /* Write Disable*/
#define EEPROM_CMD_RDSR    		0x05    /* Read Status Register*/
#define EEPROM_CMD_WRSR    		0x01    /* Write Status Register*/
#define EEPROM_CMD_READ    		0x03    /* Read from Memory Array*/
#define EEPROM_CMD_WRITE   		0x02    /* Write to Memory Array*/
/* EEPROM SPI status */
#define EEPROM_STATUS_SRWD    	0x80    /* Status Register Write Disable*/
#define EEPROM_STATUS_BP      	0x0C    /* Block Protect*/
#define EEPROM_STATUS_WEL     	0x02    /* Write Enable*/
#define EEPROM_STATUS_WIP     	0x01    /* Write in Progress*/

#define EEPROM_MAX_RETRY_COUNT	0x02 /*retry 3 times*/

typedef enum
{
	EEPROM_PARTITION_NONE= 0,
	EEPROM_PARTITION_METER_LOG= 1,
	EEPROM_PARTITION_RADIO_LOG= 2,
	EEPROM_PARTITION_MAX
}EEPROM_Partition;

typedef enum
{
    EEPROM_STATUS_SUCCESS = 0,
    EEPROM_STATUS_BUSY,
    EEPROM_STATUS_TXRX_TIMEOUT,
    EEPROM_STATUS_VALIDATE_ERROR
}EEPROM_Job_Status;

typedef enum
{
    EEPROM_STATE_IDLE= 0,
    EEPROM_STATE_READ_RDSR_REGISTER,
    EEPROM_STATE_CHECK_WRITE_BUSY,
    EEPROM_STATE_SET_WRITE_ENABLE,
    EEPROM_STATE_WRITE_DATA_1,
    EEPROM_STATE_WRITE_DATA_2,
    EEPROM_STATE_WRITE_DATA_3,
    EEPROM_STATE_READ_RDSR_REGISTER_2,
    EEPROM_STATE_CHECK_WRITE_BUSY_2,
    EEPROM_STATE_VALIDATE_DATA_1,
    EEPROM_STATE_VALIDATE_DATA_2,
    EEPROM_STATE_READ_DATA_1,
    EEPROM_STATE_READ_DATA_2,
    EEPROM_STATE_READ_DATA_3,
    EEPROM_STATE_READ_DATA_4
} EEPROM_Job_States;

typedef struct
{
	EEPROM_Job_States state;
	EEPROM_Partition partition;
    uint8_t *dataPtr;
    uint16_t dataLen;
    uint32_t dataAddress;
    EEPROM_Job_Status status;
    uint8_t timeout;
    uint8_t retryCounter;

}EEPROM_Job_TypeDef;

void EEPROM_Init(void);
void EEPROM_Job(void);
void EEPROM_WriteJob(EEPROM_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint8_t _timeout);
void EEPROM_ReadJob(EEPROM_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint8_t _timeout);
EEPROM_Job_Status EEPROM_GetJobStatus(void);
uint8_t EEPROM_GetJobState(void);

#endif /* METER_LOG_EEPROM_H_ */
