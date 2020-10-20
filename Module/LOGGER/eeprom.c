/*
 * eeprom.c
 *
 *  Created on: 14 May 2018
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "eeprom.h"
#include "spi.h"
#include "mgt.h"

static uint32_t uwTimeoutValue= 0;

uint32_t ulEepromStartAddress[]= 	{EEPROM_PARTITION_NONE_START_ADDR, 	EEPROM_PARTITION_1_START_ADDR, 	EEPROM_PARTITION_2_START_ADDR};
uint32_t ulEepromLastAddress[]= 	{EEPROM_PARTITION_NONE_LAST_ADDR, 	EEPROM_PARTITION_1_LAST_ADDR, 	EEPROM_PARTITION_2_LAST_ADDR};
uint32_t ulEepromSize[]= 			{EEPROM_PARTITION_NONE_SIZE,		EEPROM_PARTITION_1_SIZE, 		EEPROM_PARTITION_2_SIZE};

__IO uint8_t pucTxBytes[4+ EEPROM_PAGE_SIZE];
__IO uint8_t pucRxBytes[4+ (EEPROM_PAGE_SIZE* 2)];/*TODO: the size of this buffer give me the infamous "out of order log transmission" bug!!*/
__IO uint8_t *pucWriteData= &pucTxBytes[4];//pucTxBytes[0]: cmd, pucTxBytes[1-3]: address
__IO uint8_t *pucCmdReply= &pucRxBytes[1];//pucRxBytes[0] is rubbish data from spi clock
__IO uint8_t *pucReadData= &pucRxBytes[4];//pucRxBytes[0-3] are rubbish data from spi clock

uint32_t ulDataAddress;
uint16_t uwDataLen;
uint16_t uwDataLenToFetch;
uint8_t *pucDataPtr;

EEPROM_Job_TypeDef eEepromJob = {
	    .state= EEPROM_STATE_IDLE,
		.partition= EEPROM_PARTITION_NONE,
	    .dataPtr= NULL,
	    .dataLen= 0,
	    .dataAddress= 0,
	    .status= EEPROM_STATUS_SUCCESS,
	    .timeout= 0,
		.retryCounter= 0
};

SPI_TransactionTypeDef eEepromSpiTrx;

void EEPROM_CSPin(uint8_t _level)
{
	if(0== _level)
	{
		LL_GPIO_ResetOutputPin(CS_EEPROM_GPIO_Port, CS_EEPROM_Pin);
	}
	else
	{
		LL_GPIO_SetOutputPin(CS_EEPROM_GPIO_Port, CS_EEPROM_Pin);
	}
}

void EEPROM_Init(void)
{
	/* CS pin */
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	//LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);

	LL_GPIO_SetOutputPin(CS_EEPROM_GPIO_Port, CS_EEPROM_Pin);
	GPIO_InitStruct.Pin = CS_EEPROM_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	LL_GPIO_Init(CS_EEPROM_GPIO_Port, &GPIO_InitStruct);

	eEepromSpiTrx.CSPin= EEPROM_CSPin;
	eEepromSpiTrx.TransactionCompletedCb= NULL;
	SPI_Init();
}

void EEPROM_SetTimeout(uint16_t _seconds)
{
    uwTimeoutValue= RTC_GetSecondsTick()+ _seconds;
    RTC_RequestSecondsTick(_seconds);
}

bool EEPROM_IsTimeout(void)
{
    if(uwTimeoutValue<= RTC_GetSecondsTick())
    {
        return true;
    }

    return false;
}

ErrorStatus EEPROM_TxCmd(uint8_t _cmd, uint16_t _timeout)
{
    pucTxBytes[0]= _cmd;

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucTxBytes;
    eEepromSpiTrx.bufferLen= 1;
    if(SUCCESS== SPI_Enqueue(&eEepromSpiTrx))
    {
        EEPROM_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus EEPROM_TxRxCmd(uint8_t _cmd, uint16_t _timeout)
{
	pucTxBytes[0]= _cmd;//1st byte as cmd
    pucTxBytes[1]= 0xFF;//2nd byte to fetch reply

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucRxBytes;
    eEepromSpiTrx.bufferLen= 2;
    if(SUCCESS== SPI_Enqueue(&eEepromSpiTrx))
    {
        EEPROM_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus EEPROM_WriteData(uint32_t _address, const uint8_t *_data, uint16_t _len, uint16_t _timeout)
{
	pucTxBytes[0]= EEPROM_CMD_WRITE;
    pucTxBytes[1]= (uint8_t)(_address>> 16);
    pucTxBytes[2]= (uint8_t)(_address>> 8);
    pucTxBytes[3]= (uint8_t)(_address);
    memcpy((uint8_t *)pucTxBytes+ 4, _data, _len);

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucTxBytes;
    eEepromSpiTrx.bufferLen= 4+ _len;
    if(SUCCESS== SPI_Enqueue(&eEepromSpiTrx))
    {
        EEPROM_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus EEPROM_ReadData(uint32_t _address, uint16_t _len, uint16_t _timeout)
{
	pucTxBytes[0]= EEPROM_CMD_READ;
    pucTxBytes[1]= (uint8_t)(_address>> 16);
    pucTxBytes[2]= (uint8_t)(_address>> 8);
    pucTxBytes[3]= (uint8_t)(_address);

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucRxBytes;
    eEepromSpiTrx.bufferLen= 4+ _len;
    if(SUCCESS== SPI_Enqueue(&eEepromSpiTrx))
    {
        EEPROM_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

void EEPROM_Job(void)
{
    switch(eEepromJob.state)
    {
        case EEPROM_STATE_IDLE:
            break;

        case EEPROM_STATE_READ_RDSR_REGISTER:
        	eEepromJob.status= EEPROM_STATUS_BUSY;

            if(SUCCESS== EEPROM_TxRxCmd(EEPROM_CMD_RDSR, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_CHECK_WRITE_BUSY;
            }
            break;

        case EEPROM_STATE_CHECK_WRITE_BUSY:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            if(1== (pucCmdReply[0]& EEPROM_STATUS_WIP))//write busy
            {
                eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
            }
            else
            {
                eEepromJob.state= EEPROM_STATE_SET_WRITE_ENABLE;
            }
            break;

        case EEPROM_STATE_SET_WRITE_ENABLE:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== EEPROM_TxCmd(EEPROM_CMD_WREN, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_WRITE_DATA_1;
            }
            break;

        case EEPROM_STATE_WRITE_DATA_1:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

    		pucDataPtr= eEepromJob.dataPtr;/*this will be incremented if there is iteration*/
    		ulDataAddress= eEepromJob.dataAddress;
    		uwDataLen= eEepromJob.dataLen;
    		ulDataAddress+= ulEepromStartAddress[eEepromJob.partition];/*plus address offset*/

        case EEPROM_STATE_WRITE_DATA_2:
        	/*if address not in range we roll over*/
        	while(ulDataAddress> ulEepromLastAddress[eEepromJob.partition])
        	{
        		ulDataAddress-= ulEepromSize[eEepromJob.partition];
        	}

        	if((ulDataAddress+ uwDataLen)<= (ulEepromLastAddress[eEepromJob.partition]+ 1))
        	{
        		/*data to write is within start and last address*/
        		uwDataLenToFetch= uwDataLen;
        	}
        	else
        	{
        		/*data to write exceeds start and last address, so we fetch in-range first*/
        		uwDataLenToFetch= (ulEepromLastAddress[eEepromJob.partition]- ulDataAddress)+ 1;
        	}
        	eEepromJob.state= EEPROM_STATE_WRITE_DATA_3;

        case EEPROM_STATE_WRITE_DATA_3:
            if(SUCCESS== EEPROM_WriteData(ulDataAddress, pucDataPtr, uwDataLenToFetch, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER_2;
            }
            break;

        case EEPROM_STATE_READ_RDSR_REGISTER_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== EEPROM_TxRxCmd(EEPROM_CMD_RDSR, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_CHECK_WRITE_BUSY_2;
            }
            break;

        case EEPROM_STATE_CHECK_WRITE_BUSY_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            if(1== (pucCmdReply[0]& EEPROM_STATUS_WIP))//write busy
            {
                eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER_2;
            }
            else
            {
                eEepromJob.state= EEPROM_STATE_VALIDATE_DATA_1;
            }

            break;

        case EEPROM_STATE_VALIDATE_DATA_1:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== EEPROM_ReadData(ulDataAddress, uwDataLenToFetch, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_VALIDATE_DATA_2;
            }
            break;

        case EEPROM_STATE_VALIDATE_DATA_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }
            if(0!= memcmp((uint8_t *)pucReadData, pucDataPtr, uwDataLenToFetch))
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_VALIDATE_ERROR;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            ulDataAddress+= uwDataLenToFetch;
            uwDataLen-= uwDataLenToFetch;
            pucDataPtr+= uwDataLenToFetch;

        	/*we decrement len every iteration, if len is 0 meaning all data fetched.*/
        	if(0== uwDataLen)
        	{
                eEepromJob.status= EEPROM_STATUS_SUCCESS;
                eEepromJob.state= EEPROM_STATE_IDLE;
        	}
        	else
        	{
                eEepromJob.state= EEPROM_STATE_WRITE_DATA_2;/*next iteration*/
        	}
            break;

/*READING EEPROM IS FROM THIS STATE*/
        case EEPROM_STATE_READ_DATA_1:
        	eEepromJob.status= EEPROM_STATUS_BUSY;

    		pucDataPtr= eEepromJob.dataPtr;/*this will be incremented if there is iteration*/
    		ulDataAddress= eEepromJob.dataAddress;
    		uwDataLen= eEepromJob.dataLen;
    		ulDataAddress+= ulEepromStartAddress[eEepromJob.partition];/*plus address offset*/

        case EEPROM_STATE_READ_DATA_2:
        	/*if address not in range we roll over*/
        	while(ulDataAddress> ulEepromLastAddress[eEepromJob.partition])
        	{
        		ulDataAddress-= ulEepromSize[eEepromJob.partition];
        	}

        	if((ulDataAddress+ uwDataLen)<= (ulEepromLastAddress[eEepromJob.partition]+ 1))
        	{
        		/*data to fetch is within start and last address*/
        		uwDataLenToFetch= uwDataLen;
        	}
        	else
        	{
        		/*data to fetch exceeds start and last address, so we fetch in-range first*/
        		uwDataLenToFetch= (ulEepromLastAddress[eEepromJob.partition]- ulDataAddress)+ 1;
        	}
        	eEepromJob.state= EEPROM_STATE_READ_DATA_3;

        case EEPROM_STATE_READ_DATA_3:
            if(SUCCESS== EEPROM_ReadData(ulDataAddress, uwDataLenToFetch, eEepromJob.timeout))
            {
            	eEepromJob.state= EEPROM_STATE_READ_DATA_4;
            }
            break;

        case EEPROM_STATE_READ_DATA_4:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== EEPROM_IsTimeout()))
            {
                break;
            }
            else if(true== EEPROM_IsTimeout())
            {
                if(EEPROM_MAX_RETRY_COUNT< eEepromJob.retryCounter)
                {
                	eEepromJob.retryCounter++;
                    eEepromJob.state= EEPROM_STATE_READ_DATA_1;
                }
                else
                {
                    eEepromJob.status= EEPROM_STATUS_TXRX_TIMEOUT;
                    eEepromJob.state= EEPROM_STATE_IDLE;
                }
                break;
            }

            memcpy(pucDataPtr, (uint8_t *)pucReadData, uwDataLenToFetch);

            ulDataAddress+= uwDataLenToFetch;
            uwDataLen-= uwDataLenToFetch;
            pucDataPtr+= uwDataLenToFetch;

        	/*we decrement len every iteration, if len is 0 meaning all data fetched.*/
        	if(0== uwDataLen)
        	{
                eEepromJob.status= EEPROM_STATUS_SUCCESS;
                eEepromJob.state= EEPROM_STATE_IDLE;
        	}
        	else
        	{
                eEepromJob.state= EEPROM_STATE_READ_DATA_2;/*next iteration*/
        	}
            break;

        default:
			MGT_FailsaveReboot();
            break;
    }
}

void EEPROM_WriteJob(EEPROM_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint8_t _timeout)
{
    eEepromJob.state= EEPROM_STATE_READ_RDSR_REGISTER;
    eEepromJob.partition= _partition;
    eEepromJob.dataPtr= _dataPtr;
    eEepromJob.dataLen= _dataLen;
    eEepromJob.dataAddress= _dataAddress;
    eEepromJob.timeout= _timeout;
    eEepromJob.retryCounter= 0;
}

void EEPROM_ReadJob(EEPROM_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint8_t _timeout)
{
    eEepromJob.state= EEPROM_STATE_READ_DATA_1;
    eEepromJob.partition= _partition;
    eEepromJob.dataPtr= _dataPtr;
    eEepromJob.dataLen= _dataLen;
    eEepromJob.dataAddress= _dataAddress;
    eEepromJob.timeout= _timeout;
    eEepromJob.retryCounter= 0;
}

EEPROM_Job_Status EEPROM_GetJobStatus(void)
{
    return eEepromJob.status;
}

EEPROM_Job_States EEPROM_GetJobState(void)
{
	if(EEPROM_STATE_IDLE== eEepromJob.state)
    {
    	return 0;
    }
    return 1;
}

