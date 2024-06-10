/*
 * configuration.c
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "cfg.h"
#include "cfg_keys.h"
#include "dbg.h"

//#define DBG_PrintLine(...)
//#define DBG_Print(...)

static uint16_t 	CFG_GetConfigVersion(uint32_t _eepromAddress);
static void 		CFG_ReadStruct(Config_t *_cfg, uint32_t _eepromAddress);
static ErrorStatus 	CFG_WriteStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);

uint32_t CFG_GetChecksum(uint8_t *_ptr, uint32_t _length)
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
uint32_t CFG_GetFWUChecksum(uint16_t _crc, uint8_t *_buf, uint32_t _len) /*TODO: change this to hardware checksum(faster)*/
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

#ifdef COMMENT
static uint16_t CFG_GetConfigVersion(uint32_t _eepromAddress)
{
	uint16_t _configVersion= *((__IO uint16_t*)(_eepromAddress+ 4));/*2 bytes len, 5th bytes from top*/

	return _configVersion;
}
#endif

ErrorStatus CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address)
{
	if(true== FAILSAFE_CFG_IsCorrupted())
	{
 		//DBG_Print("Config Corrupted.\r\n");
		return ERROR;
	}

	ErrorStatus _status= SUCCESS;
	uint32_t _checksumRead= ((uint32_t*)_address)[0];
	uint32_t _checksumCalculated= CFG_GetChecksum((uint8_t*)(_address+ 4), _length- 4);

	if(0xFFFF== _checksumRead)
	{
		//DBG_PrintLine("Checksum virgin(%d bytes).", _length);
		_status= ERROR;
	}
	else if(_checksumRead== _checksumCalculated)/*check sum is correct*/
	{
		//DBG_PrintLine("Checksum OK(%d bytes).", _length);
//		for(int i= 0; i< _length; i++)
//		{
//			_struct[i]= *((__IO uint8_t*)(_address+ (i)));
//		};
		for(int i= 0; i< _length; i+= 8)
		{
			memcpy(_struct+ i, (uint64_t*)(_address+ i), 8);
		}
	}
	else
	{
		DBG_PrintLine("Checksum FAILED(%d bytes).", _length);
		_status= ERROR;
	}
	return _status;
}

static void CFG_ReadStruct(Config_t *_cfg, uint32_t _eepromAddress)
{
	/*CFG_ReadStruct won't overwrite buffer if checksum failed, thus if failed, default valuye is loaded.*/
	DBG_Print("Flash_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->flash), 	sizeof(Flash_t), 		CFG_CONFIG_ADDRESS_FLASH);
	DBG_Print("System_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 		CFG_CONFIG_ADDRESS_SYSTEM);
	DBG_Print("FAILSAFE_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(FAILSAFE_t), 	CFG_CONFIG_ADDRESS_FAILSAFE);
	DBG_Print("DIAG_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->diagnostic),sizeof(DIAG_t), 		CFG_CONFIG_ADDRESS_DIAG);
	DBG_Print("PULSER_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->pulser), 	sizeof(PULSER_t), 		CFG_CONFIG_ADDRESS_PULSER);
	DBG_Print("LOG_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->log),		sizeof(LOG_t), 			CFG_CONFIG_ADDRESS_LOG);
	DBG_Print("SENSOR_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->sensors), 	sizeof(SENSOR_t), 		CFG_CONFIG_ADDRESS_SENSOR);
	DBG_Print("ALARM_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->alarm), 	sizeof(ALARM_t), 		CFG_CONFIG_ADDRESS_ALARM);
	DBG_Print("NBIOT_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->nbiot), 	sizeof(NBIOT_t), 		CFG_CONFIG_ADDRESS_NBIOT);
	DBG_Print("Used: %d out of %d bytes. Remaining: %d bytes.\r\n\r\n", CFG_CONFIG_ADDRESS_END- CFG_PARTITION_CONFIG_ADDR, CFG_PARTITION_CONFIG_SIZE, CFG_PARTITION_CONFIG_SIZE- (CFG_CONFIG_ADDRESS_END- CFG_PARTITION_CONFIG_ADDR));
}

static ErrorStatus CFG_WriteStruct(uint8_t *_struct, uint16_t _length, uint32_t _address)
{
	uint32_t _checksumRam= CFG_GetChecksum((uint8_t*)(_struct+ 4), _length- 4);/*calculated cheksum*/
	HAL_StatusTypeDef _status;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);

	((uint32_t *)_struct)[0]= _checksumRam;

	_length/= 8;/*we can only program in double-word aligned, so struct are expected to be double-word aligned*/
	for(int i= 0; i< _length; i++)
	{
		__IO uint64_t _data;
		memcpy(&_data, _struct, sizeof(uint64_t));
		_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, _data);
		_address+= 8;
		_struct+= 8;

		if(HAL_OK!= _status)
		{
			//DBG_Print("CFG_WriteStruct: error, _address: %d\r\n", _address);
			HAL_FLASH_Lock();
			return ERROR;
		}
	}

	HAL_FLASH_Lock();
	return SUCCESS;
}

ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length)
{
	HAL_StatusTypeDef _status= HAL_OK;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);

	/*we can only program in double-word aligned, so struct are expected to be double-word aligned*/
	if(0!= (_length% 8))
	{
		//DBG_Print("CFG_WriteProgram: length error\r\n");
		return ERROR;
	}
	_length/= 8;

	for(int i= 0; i< _length; i++)
	{
		__IO uint64_t _data;
		__IO uint64_t _flashData= ((uint64_t *)_address)[0];
		memcpy(&_data, _writeBuffer, sizeof(uint64_t));
		if(_flashData!= _data)/*rewrite would failed, need to erase again.*/
		{
			_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, _data);
			if(HAL_OK!= _status)
			{
				_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, _data);
				if(HAL_OK!= _status)
				{
					_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, _data);
				}
			}
		}
		_address+= 8;
		_writeBuffer+= 8;
		if(HAL_OK!= _status)
		{
			//DBG_Print("HAL_FLASH_Program: error, _address: %d\r\n", _address);
			break;
		}
	}

	HAL_FLASH_Lock();
	if(HAL_OK!= _status)
	{
		return ERROR;
	}
	return SUCCESS;
}

ErrorStatus CFG_ErasePartition(CFG_FlashPartition_t _partition)
{
	FLASH_EraseInitTypeDef _eraseInitStruct;
	uint8_t _retry= 3;
	uint32_t _pageError= 0;

cfg_erase_partition_retry:
	_eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
	_eraseInitStruct.Banks= FLASH_BANK_1;/*only have one bank for stm32l431/433*/

	switch(_partition)
	{
		case PARTITION_1_FlashPartition:
			_eraseInitStruct.Page= (CFG_PARTITION_1_ADDR- FLASH_BASE)/ FLASH_PAGE_SIZE;
			_eraseInitStruct.NbPages= CFG_PARTITION_SIZE/ FLASH_PAGE_SIZE;
			break;
		case PARTITION_2_FlashPartition:
			_eraseInitStruct.Page= (CFG_PARTITION_2_ADDR- FLASH_BASE)/ FLASH_PAGE_SIZE;
			_eraseInitStruct.NbPages= CFG_PARTITION_SIZE/ FLASH_PAGE_SIZE;
			break;
		case PARTITION_CONFIG_FlashPartition:
			_eraseInitStruct.Page= (CFG_PARTITION_CONFIG_ADDR- FLASH_BASE)/ FLASH_PAGE_SIZE;
			_eraseInitStruct.NbPages= CFG_PARTITION_CONFIG_SIZE/ FLASH_PAGE_SIZE;
			break;
		default:
			return ERROR;
	}

//	DBG_Print("partition: %d.\r\n", _partition);
//	DBG_Print("_eraseInitStruct.TypeErase: %d.\r\n", _eraseInitStruct.TypeErase);
//	DBG_Print("_eraseInitStruct.Banks: %d.\r\n", _eraseInitStruct.Banks);
//	DBG_Print("_eraseInitStruct.Page: %d.\r\n", _eraseInitStruct.Page);
//	DBG_Print("_eraseInitStruct.NbPages: %d.\r\n", _eraseInitStruct.NbPages);

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);
	if(HAL_OK!= HAL_FLASHEx_Erase(&_eraseInitStruct, &_pageError))
	{
		DBG_Print("HAL_FLASHEx_Erase Error.\r\n");
		HAL_FLASH_Lock();
		if(0!= --_retry)
		{
			goto cfg_erase_partition_retry;
		}
		return ERROR;
	}

	HAL_FLASH_Lock();
	//DBG_Print("HAL_FLASHEx_Erase Success.\r\n");
	return SUCCESS;
}

bool CFG_IsInPartition(CFG_FlashPartition_t _partition, uint32_t _startAddress, uint16_t _length)
{
	uint32_t _endAddress= _startAddress+ _length;
	uint32_t _partitionStart;
	uint32_t _partitionEnd;

	switch(_partition)
	{
		case PARTITION_1_FlashPartition:
			_partitionStart= CFG_PARTITION_1_ADDR;
			_partitionEnd= CFG_PARTITION_1_ADDR+ CFG_PARTITION_SIZE;
			break;
		case PARTITION_2_FlashPartition:
			_partitionStart= CFG_PARTITION_2_ADDR;
			_partitionEnd= CFG_PARTITION_2_ADDR+ CFG_PARTITION_SIZE;
			break;
		case PARTITION_CONFIG_FlashPartition:
			_partitionStart= CFG_PARTITION_CONFIG_ADDR;
			_partitionEnd= CFG_PARTITION_CONFIG_ADDR+ CFG_PARTITION_CONFIG_SIZE;
			break;
		default:
			return false;
	}

	if(((_startAddress>= _partitionStart)&& (_startAddress< _partitionEnd))
		|| 	((_endAddress>= _partitionStart)&& (_endAddress< _partitionEnd)))
	{
		return true;
	}

	return false;
}

ErrorStatus CFG_Store(Config_t *_cfg)
{
	ErrorStatus _status;
	uint32_t _eepromAddress= CFG_PARTITION_CONFIG_ADDR;

	//IOCTRL_MainPower_Enable(true);/*IO_PINS_Power_Enable(true)*/;/*when writing to flash it's crucial to have the power on all the time*/
	LL_mDelay(5);/*untested delay supposedly for power stabilization. this delay is minor compared to writing to eeprom itself*/

	_status= CFG_ErasePartition(PARTITION_CONFIG_FlashPartition);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->flash), 		sizeof(Flash_t), 		_eepromAddress); _eepromAddress+= sizeof(Flash_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->system), 		sizeof(System_t), 		_eepromAddress); _eepromAddress+= sizeof(System_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(FAILSAFE_t), 	_eepromAddress); _eepromAddress+= sizeof(FAILSAFE_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->diagnostic), 	sizeof(DIAG_t), 		_eepromAddress); _eepromAddress+= sizeof(DIAG_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->pulser), 		sizeof(PULSER_t), 		_eepromAddress); _eepromAddress+= sizeof(PULSER_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->log), 			sizeof(LOG_t), 			_eepromAddress); _eepromAddress+= sizeof(LOG_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->sensors), 		sizeof(SENSOR_t), 		_eepromAddress); _eepromAddress+= sizeof(SENSOR_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->alarm), 		sizeof(ALARM_t), 		_eepromAddress); _eepromAddress+= sizeof(ALARM_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->nbiot), 		sizeof(NBIOT_t),		_eepromAddress); _eepromAddress+= sizeof(NBIOT_t);

	//IOCTRL_MainPower_Enable(config.misc.powerEnabled);/*IO_PINS_Power_Enable(config.misc.powerEnabled)*/;/*revert back to previous*/
	//LL_mDelay(2000);

	return _status;
}

ErrorStatus CFG_Load(Config_t *_cfg)
{
	uint8_t _status= SUCCESS;
	uint32_t _address= CFG_PARTITION_CONFIG_ADDR;
	Flash_t _flash;
	bool _useDefaultConfig= (0b1== (LL_RTC_BAK_GetRegister(RTC, OPERATIONAL_FLAGS_BKPReg)& 0b1))? true: false;;

	if(SUCCESS!= CFG_ReadSingleStruct((uint8_t *)&(_flash), sizeof(Flash_t), CFG_PARTITION_CONFIG_ADDR))
	{
		_flash.configVersion= 0;
	}

	if(true== _useDefaultConfig)
	{
		uint32_t _operationalFlags= LL_RTC_BAK_GetRegister(RTC, OPERATIONAL_FLAGS_BKPReg)& (~0b1);
		LL_RTC_BAK_SetRegister(RTC, OPERATIONAL_FLAGS_BKPReg, _operationalFlags);
	}
	else if((_flash.configVersion< CFG_MIN_CONFIG_VERSION)|| (_flash.configVersion> CFG_CONFIG_VERSION))
	{
		/*limit of supported config backward/forward*/
	}
	else
	{
		NBIOT_t _nbiot= _cfg->nbiot;

		CFG_ReadStruct(_cfg, _address);

		if(CFG_CONFIG_VERSION!= _flash.configVersion)
		{
			switch(_flash.configVersion)
			{
				case 0x0012://v1.5.N.62032a0 config
				case 0x0013:
				case 0x0014:
				case 0x0015:
				case 0x0016:
				case 0x0017:
				case 0x0018:
//					_cfg->nbiot.restartDelay_s= HOUR_TO_SECONDS(3);
//					/*All of the meters previously deployed are using gkcoap*/
//					_cfg->nbiot.gkcoap.enabled= true;
//					_cfg->nbiot.gkcoap.reportStartMask= 0xFFFFFFFF00000000;/*0xYYMMDDhhmmss0000*/
//					_cfg->nbiot.gkcoap.reportInterval_s= HOUR_TO_SECONDS(1);//HOUR_TO_MILISECONDS(1);
//					_cfg->nbiot.gkcoap.packetType= 0x32;
//					_cfg->nbiot.gkcoap.logTickType= HOUR_TickType;
//					_cfg->nbiot.gkcoap.logTickSize= 1;
//					_cfg->nbiot.gkcoap.logTickStartMask= 0xFFFF0000;
//					/*Need to get previous pulser info*/
//					void *_pulserCfgAddr= (void *)CFG_CONFIG_ADDRESS_PULSER;
//					_cfg->pulser.mode= *((uint8_t *)(_pulserCfgAddr+ 5));
//					/*Also need to set their meter model*/
//					switch(_cfg->pulser.mode)
//					{
//						case TRACSENS_Mode:
//						case TRACSENSi_Mode:
//							/*pulser config is not forward compatible*/
//							_cfg->pulser.weight_liter= *((float *)(_pulserCfgAddr+ 8));/*after padding*/
//							if(0.25== _cfg->pulser.weight_liter)
//							{
//								_cfg->system.meterModel= 250;
//							}
//							else if(2.5== _cfg->pulser.weight_liter)
//							{
//								_cfg->system.meterModel= 251;
//							}
//							break;
//						case ELSTER_Mode:
//							/*pulser config and meter model already forward compatible*/
//							break;
//						default:
//							break;
//					}
//					_cfg->sensors.battery.designCapacity_Ah= 14.0;/*Total 19.0. 3% discharge yearly. 12.0(15yrs) 14.0(10yrs)in Ah*/
//					_cfg->sensors.battery.lowThreshold= 10.0;

				case 0x0019:
//					/*at 0x0020 we start to migrate QH monitoring variables to RTC registers for better reliability*/
//					/*force reset the counter since previous flash variables were highly unreliable*/
//					_cfg->sensors.battery.rteQHMultiplier= 0;
//					LL_RTC_BAK_SetRegister(RTC, SNSR_QH_MULT_BKPReg, _cfg->sensors.battery.rteQHMultiplier);

				case 0x0020:
				case 0x0021:
					_cfg->pulser.tracsens.enableErrorPatternCheck= true;

//					_cfg->nbiot.gkcoap.enabled= true;
//					_cfg->nbiot.gkcoap.alarmActivePeriod_s= 1440;//120;/*active for 2 mins by default for ptp*/
//
//					_cfg->nbiot.lwm2m.enabled= true;
//					_cfg->nbiot.lwm2m.enableBootstrap= true;
//					_cfg->nbiot.lwm2m.registerBackoff_s= 28800;
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.serverIP, "18.142.171.195");
//					_cfg->nbiot.lwm2m.defaultConnection.serverPort= 5784;
//					_cfg->nbiot.lwm2m.defaultConnection.endpointName[0]= '\0';/*to auto set endpoint name as PUB's Decada format.*/
//					_cfg->nbiot.lwm2m.defaultConnection.securityMode= PSK_Bc66LinkLwm2mSecurityMode;
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.pskId, "GK");
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.psk, "6B552929767446753678");
//
//					LWOBJ_Obj_t *_readings= &(_cfg->nbiot.lwm2m.lwObj[PRACT_GET_READING_ObjName]);
//					_readings->resource[PERIODIC_INTERVAL_PractResource].value.integer= 3600;
//					_readings->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer= 86400;
//					UTILI_Array_CopyString(_readings->resource[START_MASK_PractResource].value.string, "--------0000");
//					UTILI_Array_CopyString(_readings->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string,"------000000");
//
//					LWOBJ_Obj_t *_status= &(_cfg->nbiot.lwm2m.lwObj[PRACT_GET_STATUS_ObjName]);
//					_status->resource[PERIODIC_INTERVAL_PractResource].value.integer= 86400/ 2;
//					_status->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer= 86400*21;/*every 3 weeks*/
//					UTILI_Array_CopyString(_status->resource[START_MASK_PractResource].value.string, "--------0000");
//					UTILI_Array_CopyString(_status->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string,"------000000");
//
//					_cfg->nbiot.lwm2m.dtmon.rte[ALARMS_DtmonInstance].settings.alarms.activePeriod_s= 86400;
//					_cfg->nbiot.lwm2m.dtmon.rte[ALARMS_DtmonInstance].settings.alarms.nrtBackflowSamplingPeriod_s= 86400;
//
//					_cfg->nbiot.lwm2m.diversifyPractDispatchMask= true;/*special: diversification relies on sno*/
//					_cfg->nbiot.lwm2m.practDispatchMaskInterval= 3;
//					_cfg->nbiot.lwm2m.practDispatchMaskPeriod= 7199;
//					_cfg->nbiot.lwm2m.practDispatchMaskOffset= 3600;/*pub: 1am - 4am transmit but we chose 1am - 3am to account for transmission buffer*/

				case 0x0022:
					_cfg->failsafe.saveConfigInterval_s= HOUR_TO_SECONDS(24);/*stm32l4 guaranteed write cycle max 10K*/

				case 0x0023:
					/*for PUB battery test unit settings*/
//					_cfg->nbiot.restartDelay_s= MINUTE_TO_SECONDS(30);
//
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.serverIP, "118.189.126.182");
//					_cfg->nbiot.lwm2m.defaultConnection.serverPort= 5682;
//					_cfg->nbiot.lwm2m.defaultConnection.endpointName[0]= '\0';/*to auto set endpoint name as PUB's Decada format.*/
//					_cfg->nbiot.lwm2m.defaultConnection.securityMode= PSK_Bc66LinkLwm2mSecurityMode;
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.pskId, "GKTest");
//					UTILI_Array_CopyString(_cfg->nbiot.lwm2m.defaultConnection.psk, "6B387A414C4344314D74");
//
//					LWOBJ_Obj_t *_readings= &(_cfg->nbiot.lwm2m.lwObj[PRACT_GET_READING_ObjName]);
//					_readings->resource[PERIODIC_INTERVAL_PractResource].value.integer= MINUTE_TO_SECONDS(1);
//					_readings->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer= MINUTE_TO_SECONDS(30);
//					UTILI_Array_CopyString(_readings->resource[START_MASK_PractResource].value.string, "----------00");
//					UTILI_Array_CopyString(_readings->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string,"--------0000");
//
//					LWOBJ_Obj_t *_status= &(_cfg->nbiot.lwm2m.lwObj[PRACT_GET_STATUS_ObjName]);
//					_status->resource[PERIODIC_INTERVAL_PractResource].value.integer= 86400/ 2;
//					_status->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer= 86400*21;/*every 3 weeks*/
//					UTILI_Array_CopyString(_status->resource[START_MASK_PractResource].value.string, "--------0000");
//					UTILI_Array_CopyString(_status->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string,"------000000");

				case 0x0024:
					_cfg->nbiot= _nbiot;

					/*RTC weren't initialized properly thus these error pattern count messed up*/
					_cfg->pulser.tracsens.rteErrorPatternCount= 0;
					_cfg->pulser.tracsens.rteErrorPatternCompensationStarted= false;
					_cfg->pulser.tracsens.rteErrorPatternState= 0;
					_cfg->pulser.tracsens.rteErrorPatternPreviousPulse= 0;
					_cfg->pulser.tracsens.rteErrorPatternJustStarted= false;

				case 0x0025:
				case 0x0026:
					_cfg->failsafe.lwm2mIgnoreCycle= 12;
					_cfg->failsafe.lwm2mAdditionMargin= 2;
					_cfg->failsafe.lwm2mMultiplierMargin= 3;
				case 0x0027:
					_cfg->nbiot.enableAttachOnMagnetTamper= true;
					_cfg->nbiot.enableAttachOnPulserThreshold= true;
					_cfg->nbiot.pulserThresholdValueForAttach_liter= 100; /*must be more than production flow test value*/
					_cfg->nbiot.enableAttachOnTiltTamper= false;
					_cfg->nbiot.tiltTamperAttachBackoff_s= HOUR_TO_SECONDS(3);/*roughly handling during installation*/
					_cfg->nbiot.lwm2m.notifyRetryBackoffMin_s= 300;
					_cfg->nbiot.lwm2m.notifyRetryBackoffMax_s= 900;
				case 0x0028:
				case 0x0029:
					_cfg->nbiot.bypassBuckBoost= false;/*bypoass does not directly solve BOR*/
					_cfg->nbiot.fastModemReboot= true;/*at this point, we are past production*/
					_cfg->nbiot.reattachWait_s= 30;
					_cfg->failsafe.PVDLevel= PWR_PVDLEVEL_1;/*lower PVD level to accomodate PTP BOR units*/
					//_cfg->failsafe.BORLevel= OB_BOR_LEVEL_0;/*BOR threshold cannot be set during firmware upgrade as this will trigger mcu POR, unlatch power*/
				case 0x0031:
					_cfg->nbiot.lwm2m.useCellTemperature= true;
					_cfg->diagnostic.rteFailsafeRebootCount= 0;
					_cfg->diagnostic.rtePVDRebootCount= 0;
					_cfg->diagnostic.rteBORCount= 0;
					_cfg->nbiot.stats.failsafeRebootCount= 0;
					_cfg->nbiot.stats.PVDRebootCount= 0;
					_cfg->nbiot.stats.BORRebootCount= 0;
					/*to add more:
				case 0xXXXX://previous config
					{
						//initialize newly added variable
					}
					*/

					/*
					For backward compatibility make sure to adjust the reserve array to match the following size:
					Checksum OK(48 bytes).
					Flash_t: Checksum OK(48 bytes).
					System_t: Checksum OK(1296 bytes).
					FAILSAFE_t: Checksum OK(384 bytes).
					DIAG_t: Checksum OK(176 bytes).
					PULSER_t: Checksum OK(432 bytes).
					LOG_t: Checksum OK(176 bytes).
					SENSOR_t: Checksum OK(296 bytes).
					ALARM_t: Checksum OK(624 bytes).
					NBIOT_t: Checksum OK(5640 bytes).
					Used: 9072 out of 12288 bytes. Remaining: 3216 bytes.
					*/
				break;/*break only on last case.*/

				default:
					_status= ERROR;
					break;
			}
		}
	}

	/*below are parameters that to be loaded not from EEPROM*/
	_cfg->flash.configVersion= CFG_CONFIG_VERSION;/*jic config misc same*/
	UTILI_Array_CopyString(_cfg->system.fwVersion, CFG_DEVICE_FIRMWARE_VERSION);
	UTILI_Array_CopyString(_cfg->system.hwVersion, CFG_DEVICE_HARDWARE_VERSION);

#if PARTITION== 2
	_cfg->flash.partition= PARTITION_2_FlashPartition;
	_cfg->flash.partitionStartAddress= CFG_PARTITION_2_ADDR;
#else
	_cfg->flash.partition= PARTITION_1_FlashPartition;
	_cfg->flash.partitionStartAddress= CFG_PARTITION_1_ADDR;
#endif
	_cfg->system.rteDisableSleep= false;


	//_cfg->nbiot.gkcoap.enabled= true;
	//_cfg->nbiot.gkcoap.reportStartMask= 0xFFFFFF0000000000;/*0xYYMMDDhhmmss0000*/
	//_cfg->nbiot.gkcoap.reportInterval_s= MINUTE_TO_SECONDS(1);//HOUR_TO_MILISECONDS(1);
	//_cfg->nbiot.gkcoap.packetType= 0x32;
	//_cfg->nbiot.gkcoap.logTickType= MINUTE_TickType;
	//_cfg->nbiot.gkcoap.logTickSize= 1;
	//_cfg->nbiot.gkcoap.logTickStartMask= 0xFFFFFF00;

//	_cfg->nbiot.lwm2m.enabled= true;
//	_cfg->nbiot.lwm2m.enableBootstrap= true;
//	_cfg->nbiot.lwm2m.serverPort= 5784;/*5683 5684(psk) 5783(bootstrap) 5784(bootstrap-PSK)*/
//	_cfg->nbiot.lwm2m.lifetime= 60;
//	_cfg->nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_PSK; /*BC66LINK_LWM2M_SECURITY_MODE_NONE BC66LINK_LWM2M_SECURITY_MODE_PSK*/

	/*maxis ip:port
	 * https://thingsboard.io/
	 *
	 * 52.163.228.72:568
	 * 20.24.153.230:56855
	 *
	 */
//#define ENDPOINT "mux_urn:imei:SMK_SAMPLE_2___\0"
//#define IP "lwm2m.thingsboard.cloud\0"
//#define PORT 5685
//#define ENDPOINT "gk-water-meter-01\0"
//#define IP "20.24.153.230\0"
//#define PORT 5685
	//memcpy(_cfg->nbiot.lwm2m.serverIP, IP, strlen(IP)+ 1);
	//_cfg->nbiot.lwm2m.serverPort= PORT;
	//memcpy(_cfg->nbiot.lwm2m.endpointName, ENDPOINT, strlen(ENDPOINT)+ 1);
	//_cfg->nbiot.lwm2m.enabled= true;
	//_cfg->nbiot.lwm2m.enableBootstrap= false;
	//_cfg->nbiot.lwm2m.lifetime_s= 3600;//3600;/*just set by app*/
	//_cfg->nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_NONE; /*BC66LINK_LWM2M_SECURITY_MODE_NONE BC66LINK_LWM2M_SECURITY_MODE_PSK*/
	//memcpy(_cfg->nbiot.lwm2m.serverIP, "223.25.247.73\0", strlen("223.25.247.73")+ 1);_cfg->nbiot.lwm2m.serverPort= 5683;//36002;/*36002 36001 5683 5684(psk) 5783(bootstrap) 5784(bootstrap-PSK)*/
	//memcpy(_cfg->nbiot.lwm2m.serverIP, "113.210.22.117\0", strlen("113.210.22.117")+ 1);
	//memcpy(_cfg->nbiot.lwm2m.serverIP, "leshan.eclipseprojects.io\0", strlen("leshan.eclipseprojects.io")+ 1);


	/*config to help stranger on quectel forum*/
//	 memcpy(_cfg->nbiot.lwm2m.endpointName, "A00001867997034736777\0",strlen("A00001867997034736777")+1);
//	 memcpy(_cfg->nbiot.lwm2m.pskId, "A00001867997034736777\0",strlen("A00001867997034736777")+1);
//	 memcpy(_cfg->nbiot.lwm2m.psk, "10203040\0",strlen("10203040")+1);

	//_cfg->alarm.backOffPeriod_ms= 300000;

	//_cfg->nbiot.gkcoap.retryBackoffMin_s= 6;
	//_cfg->nbiot.gkcoap.retryBackoffMax_s= 36;
	//coaps://demo.gkmetering.com:5684/data/v1.C.N.0.bin
	//coap://demo.gkmetering.com:5683/data/v1.C.N.0.bin

	//_cfg->nbiot.gkcoap.alarmActivePeriod_s= 120;/*active for 10 mins for ptp*/


	//DBG_Print("battery.lowThreshold offset:%d\r\n", (void*)&config.sensors.battery.lowThreshold-(void*)&config);
	//DBG_Print("nbiot.reattachWait_s offset:%d\r\n", (void*)&config.nbiot.reattachWait_s-(void*)&config);
	//DBG_Print("nbiot.enableRRCDrop offset:%d\r\n", (void*)&config.nbiot.enableRRCDrop-(void*)&config);
	//DBG_Print("nbiot.RRCDropPeriod_s offset:%d\r\n", (void*)&config.nbiot.RRCDropPeriod_s-(void*)&config);
	//DBG_Print("nbiot.downlinkWaitPeriod_s offset:%d\r\n", (void*)&config.nbiot.downlinkWaitPeriod_s-(void*)&config);
	//DBG_Print("tracsens.rteErrorPatternCount offset:%d, value:%d\r\n", (void*)&config.pulser.tracsens.rteErrorPatternCount-(void*)&config, config.pulser.tracsens.rteErrorPatternCount);
	//DBG_Print("tracsens.rteErrorPatternCompensationStarted offset:%d, value:%d\r\n", (void*)&config.pulser.tracsens.rteErrorPatternCompensationStarted-(void*)&config, config.pulser.tracsens.rteErrorPatternCompensationStarted);
	//DBG_Print("tracsens.rteErrorPatternState offset:%d, value:%d\r\n", (void*)&config.pulser.tracsens.rteErrorPatternState-(void*)&config, config.pulser.tracsens.rteErrorPatternState);
	//DBG_Print("tracsens.rteErrorPatternPreviousPulse offset:%d, value:%d\r\n", (void*)&config.pulser.tracsens.rteErrorPatternPreviousPulse-(void*)&config, config.pulser.tracsens.rteErrorPatternPreviousPulse);
	//DBG_Print("tracsens.rteErrorPatternJustStarted offset:%d, value:%d\r\n", (void*)&config.pulser.tracsens.rteErrorPatternJustStarted-(void*)&config, config.pulser.tracsens.rteErrorPatternJustStarted);
	//DBG_Print("_cfg->system.fwVersion offset:%d\r\n", (void*)&config.system.fwVersion-(void*)&config);

	//DBG_Print("rte[GET_READING_PractInstance].dispatchState:%d, value:%d\r\n", (void*)&config.nbiot.lwm2m.pract.rte[GET_READING_PractInstance].dispatchState-(void*)&config, config.nbiot.lwm2m.pract.rte[GET_READING_PractInstance].dispatchState);
	//DBG_Print("rte[GET_STATUS_PractInstance].dispatchState:%d, value:%d\r\n", (void*)&config.nbiot.lwm2m.pract.rte[GET_STATUS_PractInstance].dispatchState-(void*)&config, config.nbiot.lwm2m.pract.rte[GET_STATUS_PractInstance].dispatchState);
	//DBG_Print("rte[QUERY_PractInstance].dispatchState:%d, value:%d\r\n", (void*)&config.nbiot.lwm2m.pract.rte[QUERY_PractInstance].dispatchState-(void*)&config, config.nbiot.lwm2m.pract.rte[QUERY_PractInstance].dispatchState);

	//DBG_Print("rtePrevQH:%d, value:%d\r\n", (void*)&config.sensors.battery.rtePrevQH-(void*)&config, config.sensors.battery.rtePrevQH);
	//DBG_Print("rteQHMultiplier:%d, value:%d\r\n", (void*)&config.sensors.battery.rteQHMultiplier-(void*)&config, config.sensors.battery.rteQHMultiplier);

	//DBG_Print("_cfg->nbiot.enableLwm2mOnAttach:%d\r\n", (void*)&config.nbiot.enableLwm2mOnAttach-(void*)&config);
	//DBG_Print("_cfg->nbiot.bypassBuckBoost offset:%d, value:%d\r\n", (void*)&config.nbiot.bypassBuckBoost-(void*)&config, config.nbiot.bypassBuckBoost);
	//DBG_Print("_cfg->nbiot.skipProductionBreakpoint offset:%d, value:%d\r\n", (void*)&config.nbiot.skipProductionBreakpoint-(void*)&config, config.nbiot.skipProductionBreakpoint);
	//DBG_Print("_cfg->nbiot.iccid offset:%d, value:%s\r\n", (void*)&config.nbiot.iccid-(void*)&config, config.nbiot.iccid);
	//DBG_Print("_cfg->nbiot.lwm2m.enabled:%d\r\n", (void*)&config.nbiot.lwm2m.enabled-(void*)&config);

	//DBG_Print("nbiot.restartDelay_s:%d\r\n", (void*)&config.nbiot.restartDelay_s-(void*)&config);
	//DBG_Print("nbiot.gkcoap.logTickSize:%d\r\n", (void*)&config.nbiot.gkcoap.logTickSize-(void*)&config);
	//DBG_Print("nbiot.gkcoap.reportStartMask:%d\r\n", (void*)&config.nbiot.gkcoap.reportStartMask-(void*)&config);
	//DBG_Print("nbiot.gkcoap.reportInterval_s:%d\r\n", (void*)&config.nbiot.gkcoap.reportInterval_s-(void*)&config);
	//DBG_Print("nbiot.enableLwm2mOnAttach:%d\r\n", (void*)&config.nbiot.enableLwm2mOnAttach-(void*)&config);
	//DBG_Print("nbiot.lwm2m.enabled:%d\r\n", (void*)&config.nbiot.lwm2m.enabled-(void*)&config);
	//DBG_Print("nbiot.lwm2m.defaultConnection.serverIP:%d\r\n", (void*)&config.nbiot.lwm2m.defaultConnection.serverIP-(void*)&config);
	//DBG_Print("nbiot.lwm2m.defaultConnection.serverPort:%d\r\n", (void*)&config.nbiot.lwm2m.defaultConnection.serverPort-(void*)&config);
	//DBG_Print("nbiot.lwm2m.defaultConnection.endpointName:%d\r\n", (void*)&config.nbiot.lwm2m.defaultConnection.endpointName-(void*)&config);
	//DBG_Print("system.meterSerialNo:%d\r\n", (void*)&config.system.meterSerialNo-(void*)&config);
	//DBG_Print("system.serialNo:%d\r\n", (void*)&config.system.serialNo-(void*)&config);

	return _status;
}
