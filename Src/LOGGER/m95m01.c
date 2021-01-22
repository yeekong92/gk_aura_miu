/*
 * eeprom.c
 *
 *  Created on: 14 May 2018
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "m95m01.h"
#include "spi1.h"

static void M95M01_SetTimeout(uint32_t _ms);
static bool M95M01_IsTimeout(void);
static void M95M01_Task_Read(void);
static void M95M01_Task_Write(void);

uint32_t ulEepromStartAddress[]= 	{M95M01_CFG_PARTITION_NONE_START_ADDR, 	M95M01_CFG_PARTITION_1_START_ADDR, 	M95M01_CFG_PARTITION_2_START_ADDR};
uint32_t ulEepromLastAddress[]= 	{M95M01_CFG_PARTITION_NONE_LAST_ADDR, 	M95M01_CFG_PARTITION_1_LAST_ADDR, 	M95M01_CFG_PARTITION_2_LAST_ADDR};
uint32_t ulEepromSize[]= 			{M95M01_CFG_PARTITION_NONE_SIZE,		M95M01_CFG_PARTITION_1_SIZE, 		M95M01_CFG_PARTITION_2_SIZE};

__IO uint8_t pucTxBytes[4+ M95M01_CFG_PAGE_SIZE];
__IO uint8_t pucRxBytes[M95M01_CFG_READ_OFFSET+ (M95M01_CFG_PAGE_SIZE* 2)];/*TODO: the size of this buffer give me the infamous "out of order log transmission" bug!!*/
__IO uint8_t *pucWriteData= &pucTxBytes[4];//pucTxBytes[0]: cmd, pucTxBytes[1-3]: address
__IO uint8_t *pucCmdReply= &pucRxBytes[1];//pucRxBytes[0] is rubbish data from spi clock
__IO uint8_t *pucReadData= &pucRxBytes[M95M01_CFG_READ_OFFSET];//pucRxBytes[0-4] are rubbish data from spi clock

M95M01_Task_TypeDef eM95m01Task = {
		.type=  M95M01_TYPE_WRITE,
	    .state.write= M95M01_WRITE_STATE_IDLE,
		.partition= M95M01_PARTITION_NONE,
	    .dataPtr= NULL,
	    .dataLen= 0,
	    .dataAddress= 0,
	    .status= M95M01_STATUS_SUCCESS,
	    .timeout= 0,
		.retryCounter= 0
};

SPI1_TransactionTypeDef eEepromSpiTrx;

void M95M01_CSPin(uint8_t _level)
{
	if(0== _level)
	{
		LL_GPIO_ResetOutputPin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin);
	}
	else
	{
		LL_GPIO_SetOutputPin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin);
	}
}

void M95M01_Init(void)
{
	/* CS pin */
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	MGT_EnablePortClock(SPI1_NSS_GPIO_Port);
	LL_GPIO_SetOutputPin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin);/*to set default value*/
	GPIO_InitStruct.Pin = SPI1_NSS_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
	LL_GPIO_Init(SPI1_NSS_GPIO_Port, &GPIO_InitStruct);

	eEepromSpiTrx.CSPin= M95M01_CSPin;
	eEepromSpiTrx.TransactionCompletedCb= NULL;
	SPI1_Init();
}

static void M95M01_SetTimeout(uint32_t _ms)
{
	if(0!= _ms)
	{
		MGT_Sleep(M95M01_TaskId, _ms);
	}
}

static bool M95M01_IsTimeout(void)
{
	if(true== MGT_IsAwake(M95M01_TaskId))
	{
		DBG_Print("M95M01_IsTimeout. \r\n");
		return true;
	}
	return false;
}

ErrorStatus M95M01_TxCmd(uint8_t _cmd, uint16_t _timeout)
{
    pucTxBytes[0]= _cmd;

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucTxBytes;
    eEepromSpiTrx.bufferLen= 1;
    if(SUCCESS== SPI1_Enqueue(&eEepromSpiTrx))
    {
        M95M01_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus M95M01_TxRxCmd(uint8_t _cmd, uint16_t _timeout)
{
	pucTxBytes[0]= _cmd;//1st byte as cmd
    pucTxBytes[1]= 0xFF;//2nd byte to fetch reply

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucRxBytes;
    eEepromSpiTrx.bufferLen= 2;
    if(SUCCESS== SPI1_Enqueue(&eEepromSpiTrx))
    {
        M95M01_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus M95M01_WriteData(uint32_t _address, const uint8_t *_data, uint16_t _len, uint16_t _timeout)
{
	pucTxBytes[0]= M95M01_CMD_WRITE;
    pucTxBytes[1]= (uint8_t)(_address>> 16);
    pucTxBytes[2]= (uint8_t)(_address>> 8);
    pucTxBytes[3]= (uint8_t)(_address);
    memcpy((uint8_t *)pucTxBytes+ 4, _data, _len);

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucTxBytes;
    eEepromSpiTrx.bufferLen= 4+ _len;
    if(SUCCESS== SPI1_Enqueue(&eEepromSpiTrx))
    {
        M95M01_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

ErrorStatus M95M01_ReadData(uint32_t _address, uint16_t _len, uint16_t _timeout)
{
	pucTxBytes[0]= M95M01_CMD_READ;
    pucTxBytes[1]= (uint8_t)(_address>> 16);
    pucTxBytes[2]= (uint8_t)(_address>> 8);
    pucTxBytes[3]= (uint8_t)(_address);

    eEepromSpiTrx.txBuffer= pucTxBytes;
    eEepromSpiTrx.rxBuffer= pucRxBytes;
    eEepromSpiTrx.bufferLen= M95M01_CFG_READ_OFFSET+ _len;
    if(SUCCESS== SPI1_Enqueue(&eEepromSpiTrx))
    {
        M95M01_SetTimeout(_timeout);
        return SUCCESS;
    }

	return ERROR;
}

void M95M01_Task(void)
{
	switch(eM95m01Task.type)
	{
		case M95M01_TYPE_WRITE:
			M95M01_Task_Write();
			break;
		case M95M01_TYPE_READ:
			M95M01_Task_Read();
			break;
		default:
            eM95m01Task.status= M95M01_STATUS_UNSUPPORTED_JOB;
            eM95m01Task.state.write = M95M01_WRITE_STATE_IDLE;
			break;
	}
}

static void M95M01_Task_Write(void)
{
	static uint32_t ulDataAddress;
	static uint16_t uwDataLen;
	static uint16_t uwDataLenToWrite;
	static uint8_t *pucDataPtr;

    switch(eM95m01Task.state.write)
    {
        case M95M01_WRITE_STATE_IDLE:
            break;

        case M95M01_WRITE_STATE_READ_RDSR_REGISTER:
        	eM95m01Task.status= M95M01_STATUS_BUSY;

            if(SUCCESS== M95M01_TxRxCmd(M95M01_CMD_RDSR, eM95m01Task.timeout))
            {
            	eM95m01Task.state.write= M95M01_WRITE_STATE_CHECK_WRITE_BUSY;
            }
            break;

        case M95M01_WRITE_STATE_CHECK_WRITE_BUSY:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

            if(1== (pucCmdReply[0]& M95M01_STATUS_WIP))//write busy
            {
                eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
            }
            else
            {
                eM95m01Task.state.write= M95M01_WRITE_STATE_SET_WRITE_ENABLE;
            }
            break;

        case M95M01_WRITE_STATE_SET_WRITE_ENABLE:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== M95M01_TxCmd(M95M01_CMD_WREN, eM95m01Task.timeout))
            {
            	eM95m01Task.state.write= M95M01_WRITE_STATE_WRITE_DATA_1;
            }
            break;

        case M95M01_WRITE_STATE_WRITE_DATA_1:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

    		pucDataPtr= eM95m01Task.dataPtr;/*this will be incremented if there is iteration*/
    		ulDataAddress= eM95m01Task.dataAddress;
    		uwDataLen= eM95m01Task.dataLen;
    		ulDataAddress+= ulEepromStartAddress[eM95m01Task.partition];/*plus address offset*/

        case M95M01_WRITE_STATE_WRITE_DATA_2:
        	/*if address not in range we roll over*/
        	while(ulDataAddress> ulEepromLastAddress[eM95m01Task.partition])
        	{
        		ulDataAddress-= ulEepromSize[eM95m01Task.partition];
        	}

        	if((ulDataAddress+ uwDataLen)<= (ulEepromLastAddress[eM95m01Task.partition]+ 1))
        	{
        		/*data to write is within start and last address*/
        		uwDataLenToWrite= uwDataLen;
        	}
        	else
        	{
        		/*data to write exceeds start and last address, so we fetch in-range first*/
        		uwDataLenToWrite= (ulEepromLastAddress[eM95m01Task.partition]- ulDataAddress)+ 1;
        	}
        	eM95m01Task.state.write= M95M01_WRITE_STATE_WRITE_DATA_3;

        case M95M01_WRITE_STATE_WRITE_DATA_3:
            if(SUCCESS== M95M01_WriteData(ulDataAddress, pucDataPtr, uwDataLenToWrite, eM95m01Task.timeout))
            {
            	eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER_2;
            }
            break;

        case M95M01_WRITE_STATE_READ_RDSR_REGISTER_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== M95M01_TxRxCmd(M95M01_CMD_RDSR, eM95m01Task.timeout))
            {
            	eM95m01Task.state.write= M95M01_WRITE_STATE_CHECK_WRITE_BUSY_2;
            }
            break;

        case M95M01_WRITE_STATE_CHECK_WRITE_BUSY_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

            if(1== (pucCmdReply[0]& M95M01_STATUS_WIP))//write busy
            {
                eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER_2;
            }
            else
            {
                eM95m01Task.state.write= M95M01_WRITE_STATE_VALIDATE_DATA_1;
            }

            break;

        case M95M01_WRITE_STATE_VALIDATE_DATA_1:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }

            if(SUCCESS== M95M01_ReadData(ulDataAddress, uwDataLenToWrite, eM95m01Task.timeout))
            {
            	eM95m01Task.state.write= M95M01_WRITE_STATE_VALIDATE_DATA_2;
            }
            break;

        case M95M01_WRITE_STATE_VALIDATE_DATA_2:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;
                }
                break;
            }
            if(0!= memcmp((uint8_t *)pucReadData, pucDataPtr, uwDataLenToWrite))
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_VALIDATE_ERROR;
                    eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;

                    DBG_Print("M95M01_WRITE_VALIDATE_ERROR.\r\n");
                }
                break;
            }

            ulDataAddress+= uwDataLenToWrite;
            uwDataLen-= uwDataLenToWrite;
            pucDataPtr+= uwDataLenToWrite;

        	/*we decrement len every iteration, if len is 0 meaning all data fetched.*/
        	if(0== uwDataLen)
        	{
                eM95m01Task.status= M95M01_STATUS_SUCCESS;
                eM95m01Task.state.write= M95M01_WRITE_STATE_IDLE;

                DBG_Print("M95M01_WRITE_SUCCESS. \r\n");
        	}
        	else
        	{
                eM95m01Task.state.write= M95M01_WRITE_STATE_WRITE_DATA_2;/*next iteration*/
        	}
            break;

        default:
			MGT_FailureHandler();
            break;
    }
}

static void M95M01_Task_Read(void)
{
	static uint32_t ulDataAddress;
	static uint16_t uwDataLen;
	static uint16_t uwDataLenToFetch;
	static uint8_t *pucDataPtr;

    switch(eM95m01Task.state.read)
    {
        case M95M01_READ_STATE_IDLE:
            break;

        case M95M01_READ_STATE_READ_DATA_1:
        	eM95m01Task.status= M95M01_STATUS_BUSY;

    		pucDataPtr= eM95m01Task.dataPtr;/*this will be incremented if there is iteration*/
    		ulDataAddress= eM95m01Task.dataAddress;
    		uwDataLen= eM95m01Task.dataLen;
    		ulDataAddress+= ulEepromStartAddress[eM95m01Task.partition];/*plus address offset*/

        case M95M01_READ_STATE_READ_DATA_2:
        	/*if address not in range we roll over*/
        	while(ulDataAddress> ulEepromLastAddress[eM95m01Task.partition])
        	{
        		ulDataAddress-= ulEepromSize[eM95m01Task.partition];
        	}

        	if((ulDataAddress+ uwDataLen)<= (ulEepromLastAddress[eM95m01Task.partition]+ 1))
        	{
        		/*data to fetch is within start and last address*/
        		uwDataLenToFetch= uwDataLen;
        	}
        	else
        	{
        		/*data to fetch exceeds start and last address, so we fetch in-range first*/
        		uwDataLenToFetch= (ulEepromLastAddress[eM95m01Task.partition]- ulDataAddress)+ 1;
        	}
        	eM95m01Task.state.read= M95M01_READ_STATE_READ_DATA_3;

        case M95M01_READ_STATE_READ_DATA_3:
            if(SUCCESS== M95M01_ReadData(ulDataAddress, uwDataLenToFetch, eM95m01Task.timeout))
            {
            	eM95m01Task.state.read= M95M01_READ_STATE_READ_DATA_4;
            }
            break;

        case M95M01_READ_STATE_READ_DATA_4:
            if((false== eEepromSpiTrx.transactionCompleted)&& (false== M95M01_IsTimeout()))
            {
                break;
            }
            else if(true== M95M01_IsTimeout())
            {
                if(M95M01_CFG_MAX_RETRY_COUNT>= eM95m01Task.retryCounter)
                {
                	eM95m01Task.retryCounter++;
                    eM95m01Task.state.read= M95M01_READ_STATE_READ_DATA_1;
                }
                else
                {
                    eM95m01Task.status= M95M01_STATUS_TXRX_TIMEOUT;
                    eM95m01Task.state.read= M95M01_READ_STATE_IDLE;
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
                eM95m01Task.status= M95M01_STATUS_SUCCESS;
                eM95m01Task.state.read= M95M01_READ_STATE_IDLE;

                DBG_Print("M95M01_READ_SUCCESS. \r\n");
        	}
        	else
        	{
                eM95m01Task.state.read= M95M01_READ_STATE_READ_DATA_2;/*next iteration*/
        	}
            break;

        default:
			MGT_FailureHandler();
            break;
    }
}

void M95M01_WriteTask(M95M01_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint32_t _timeout)
{
	eM95m01Task.type= M95M01_TYPE_WRITE;
    eM95m01Task.state.write= M95M01_WRITE_STATE_READ_RDSR_REGISTER;
    eM95m01Task.partition= _partition;
    eM95m01Task.dataPtr= _dataPtr;
    eM95m01Task.dataLen= _dataLen;
    eM95m01Task.dataAddress= _dataAddress;
    eM95m01Task.timeout= _timeout;
    eM95m01Task.retryCounter= 0;
}

void M95M01_ReadTask(M95M01_Partition _partition, uint8_t *_dataPtr, uint16_t _dataLen, uint32_t _dataAddress, uint32_t _timeout)
{
	eM95m01Task.type= M95M01_TYPE_READ;
    eM95m01Task.state.read= M95M01_READ_STATE_READ_DATA_1;
    eM95m01Task.partition= _partition;
    eM95m01Task.dataPtr= _dataPtr;
    eM95m01Task.dataLen= _dataLen;
    eM95m01Task.dataAddress= _dataAddress;
    eM95m01Task.timeout= _timeout;
    eM95m01Task.retryCounter= 0;
}

M95M01_Task_Status M95M01_GetTaskStatus(void)
{
    return eM95m01Task.status;
}

bool M95M01_KeepAwake(void)
{
	switch(eM95m01Task.type)
	{
		case M95M01_TYPE_WRITE:
			if(M95M01_WRITE_STATE_IDLE== eM95m01Task.state.write)
		    {
		    	return false;
		    }
			break;

		case M95M01_TYPE_READ:
			if(M95M01_READ_STATE_IDLE== eM95m01Task.state.read)
		    {
		    	return false;
		    }
			break;
	}

    return true;
}

