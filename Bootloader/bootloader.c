/*
 * bootloader.c
 *
 *  Created on: 1 Mar 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "bootloader.h"
#include "cfg_addr.h"

typedef enum
{
	BTLDR_APP_BTLD_FlashType= 0,/*typically btldr, app & Config. App will not run during firmware update through bootloader.*/
	APP1_APP2_BTLD_FlashType,/*typically app_A,  app_B & Config. Different logical address, with embedded bootloader in each app.*/
	APP1CFG1_APP2CFG2_FlashType,/*typically app_A & app_B. Same logical address.*/
}BTLD_FlashType_t;

typedef enum
{
	NONE_FlashPartition= 0,
	PARTITION_1_FlashPartition= CFG_PARTITION_1,
	PARTITION_2_FlashPartition= CFG_PARTITION_2,
	PARTITION_CONFIG_FlashPartition= CFG_PARTITION_CONFIG,
}BTLD_FlashPartition_t;

typedef struct __attribute__((aligned(8)))
{
	uint32_t checksum;
	uint16_t configVersion;
	bool useDefaultConfig;

	/*variable to manage sectors for firmware update*/
	BTLD_FlashType_t type;
	BTLD_FlashPartition_t  partition;
	uint32_t partitionStartAddress;/*indicate which sector should we run the mcu program from*/
	uint32_t partitionLength;
	uint32_t partitionChecksum;
	uint16_t failsafeWordA;
	uint8_t reserve[16];

	//uint8_t reserve[256];/*to add more param reduce this, thus no need to do backward compatible thing. remember to set the default value after config*/
}Flash_t;

/**
 * This checksum can be verified by the following site:
 * website: https://crccalc.com/
 * data: 0050002089980008
 * input type: Hex
 * type: CRC-16/ARC
 * poly: 0x8005
 * init: 0x0000
 * result: 0xB77B
 */
#define POLY 0xa001

void BTLD_Task(void);

uint32_t BTLD_GetFWUChecksum(uint16_t _crc, uint8_t *_buf, uint32_t _len) /*TODO: change this to hardware checksum(faster)*/
{
    while (_len--)
    {
    	_crc ^= *_buf++;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    	_crc = _crc & 1 ? (_crc >> 1) ^ POLY : _crc >> 1;
    }
    return _crc;
}

uint32_t BTLD_GetChecksum(uint8_t *_ptr, uint32_t _length)
{
	uint32_t _crc32;

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_CRC);

	LL_CRC_SetPolynomialCoef(CRC, LL_CRC_DEFAULT_CRC32_POLY);
	LL_CRC_SetInitialData(CRC, LL_CRC_DEFAULT_CRC_INITVALUE);
	LL_CRC_SetInputDataReverseMode(CRC, LL_CRC_INDATA_REVERSE_NONE);
	LL_CRC_SetOutputDataReverseMode(CRC, LL_CRC_OUTDATA_REVERSE_NONE);
	LL_CRC_SetPolynomialSize(CRC, LL_CRC_POLYLENGTH_32B);

	LL_CRC_ResetCRCCalculationUnit(CRC);
	for(int i= 0; i<_length; i++)
    {
		LL_CRC_FeedData8(CRC, _ptr[i]);
    }
	_crc32= LL_CRC_ReadData32(CRC);

    LL_AHB1_GRP1_DisableClock(LL_AHB1_GRP1_PERIPH_CRC);

	return _crc32;
}

static inline void BTLD_JumpToMain(uint32_t programStartAddress)
{
	typedef void(*pMainApp)(void);
	pMainApp mainApplication;
	uint32_t mainAppAddr =  (uint32_t)programStartAddress;
	uint32_t mainAppStack = (uint32_t)*((uint32_t*)mainAppAddr);
	mainApplication = (pMainApp)*(uint32_t*)(mainAppAddr + 4); // Corrected!!!

	__disable_irq();
	__set_MSP(mainAppStack);
	SCB->VTOR = mainAppAddr;
	__enable_irq();

	mainApplication();
}

static inline void BTLD_JumpToProgram(uint32_t programStartAddress, uint32_t programLength, uint32_t programChecksum)
{
	__IO uint32_t _calculatedChecksum;

	if(
			((((uint32_t)&main)>= programStartAddress)&& (((uint32_t)&main)< (programStartAddress+ programLength)))
			|| (programLength> CFG_MCU_FLASH_SIZE)
		)
	{
		/*no need to jump*/
	}
	else
	{
		_calculatedChecksum=  BTLD_GetFWUChecksum(0x0000, (uint8_t *)programStartAddress, programLength);

	    /*jump if the CRC is valid*/
	    if(_calculatedChecksum== programChecksum)
	    {
	    	BTLD_JumpToMain(programStartAddress);
	    }
	    else
	    {
	    	BTLD_Task();
	    }
	}
}

ErrorStatus BTLD_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address)
{
	ErrorStatus _status= SUCCESS;
	uint32_t _checksumRead= ((uint32_t*)_address)[0];
	uint32_t _checksumCalculated= BTLD_GetChecksum((uint8_t*)(_address+ 4), _length- 4);

	if(0xFFFF== _checksumRead)
	{
		_status= ERROR;
	}
	else if(_checksumRead== _checksumCalculated)/*check sum is correct*/
	{
		for(int i= 0; i< _length; i+= 8)
		{
			memcpy(_struct+ i, (uint64_t*)(_address+ i), 8);
		}
	}
	else
	{
		_status= ERROR;
	}
	return _status;
}

void BTLD_InitGPIO(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Mode= LL_GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;

	/*except debug swdio(a13) and swclk(a14)*/
	GPIO_InitStruct.Pin= (	LL_GPIO_PIN_0| LL_GPIO_PIN_1| LL_GPIO_PIN_2| LL_GPIO_PIN_3| LL_GPIO_PIN_4|
							LL_GPIO_PIN_5| LL_GPIO_PIN_6| LL_GPIO_PIN_7| LL_GPIO_PIN_8| LL_GPIO_PIN_9|
							LL_GPIO_PIN_10|	LL_GPIO_PIN_11| LL_GPIO_PIN_12| LL_GPIO_PIN_15);
	//GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*except debug LSE pins. Port C only have 3 pins*/
	GPIO_InitStruct.Pin= LL_GPIO_PIN_13;
	//GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);
	LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);
	LL_GPIO_Init(GPIOH, &GPIO_InitStruct);
}

void BTLD_MainPower_Latch(void)/*this pin conflict wil 3LC*/
{
	LL_GPIO_InitTypeDef GPIO_InitStruct;

	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	LL_GPIO_SetOutputPin(PWR_EN_GPIO_Port, PWR_EN_Pin);
	GPIO_InitStruct.Pin = PWR_EN_Pin;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	LL_GPIO_Init(PWR_EN_GPIO_Port, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(PWR_EN_GPIO_Port, PWR_EN_Pin);
}

void BTLD_Task(void)
{
	BTLD_JumpToMain(CFG_PARTITION_1_ADDR);/*TODO: behaviour if cannot jump, NFC update?*/
}

#if PARTITION== 0
int main(void)
#else
int BTLD_Main(void)
#endif
{
	Flash_t _flash;

	BTLD_InitGPIO();
	BTLD_MainPower_Latch();
	if(SUCCESS== BTLD_ReadSingleStruct((uint8_t *)&(_flash), sizeof(Flash_t), CFG_PARTITION_CONFIG_ADDR))
	{
		BTLD_JumpToProgram(_flash.partitionStartAddress, _flash.partitionLength, _flash.partitionChecksum);
    }
	else
	{
		BTLD_Task();
	}

	return 0;
}
