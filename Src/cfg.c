/*
 * configuration.c
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "cfg.h"
#include "dbg.h"

static uint16_t 	CFG_GetConfigVersion(uint32_t _eepromAddress);
static ErrorStatus 	CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);
static void 		CFG_ReadStruct(Config_t *_cfg, uint32_t _eepromAddress);
static ErrorStatus 	CFG_WriteStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);

Config_t config= {
		.system.checksum= 0x09abcdef,
		.system.programStartAddress= 0x8000000,
		.system.programLength= 0x1F800,
		.system.programChecksum= 0x00000000,
		.system.hours= 0x00,
		.system.minutes= 0x00,
		.system.seconds= 0x00,
		.system.day= 0x01,
		.system.month= LL_RTC_MONTH_JANUARY,
		.system.year= 0x21,
		.system.key0=
		{
			0x26, 0x6D, 0xEB, 0xF4, 0x84, 0x42, 0xA7, 0x71,
			0x2B, 0x45, 0xA4, 0x6E, 0x26, 0xFC, 0x86, 0x34
		},
		.system.key1=
		{
			0x26, 0x3D, 0xEB, 0xB4, 0x84, 0x42, 0xA7, 0x71,
			0x2B, 0x45, 0xAE, 0x6E, 0x26, 0xF4, 0x85, 0x34
		},
		.system.key2=
		{
			0xc3, 0xd9, 0x81, 0xe8, 0x84, 0xd7, 0x04, 0xb8,
			0xfa, 0x4b, 0x27, 0xb4, 0x24, 0xc6, 0xdf, 0xc9
		},
		.system.key3=
		{
			0x31, 0x1c, 0x9c, 0x8f, 0x08, 0xcd, 0xc9, 0x8c,
			0xb6, 0x5c, 0x26, 0xee, 0x66, 0xde, 0x38, 0x96
		},

//		.system.rte.inhibitStopMode= false,
//		.system.rte.isReboot= false,
//		.system.rte.powerEnabled= false,
//		.system.rte.isNFCEHMode= false,
//
//		//.info.fwVersion= FW_VERSION_STRING,
//		//.info.hwVersion= HW_VERSION_STRING,
//		.info.mfcDate= EMPTY_STRING,
//		//.info.serialNo= SERIAL_NUMBER,//"MRP433V00000003",
//		//.info.name= NAME_STRING,//"MB-GKMV Pulser (MRP-433V)",
//		//.info.address= ADDRESS_STRING,//"1115, Jalan Puchong, Taman Meranti Jaya, 47120 Puchong, Selangor, Malaysia",
//		.info.ndefUrl= "nbiotnfc.gkmetering.com/mica/nfc_reader.html",
//		.info.note= EMPTY_STRING,//"George Kent",
//
//		.info.meterSerialNo= EMPTY_STRING,//"PBA0180700003",
//
//		.info.imei= UNINIT_STRING,
//		.info.imsi= UNINIT_STRING,
//		.info.iccid= UNINIT_STRING,
//		.info.pdpAddress= UNINIT_STRING,
//		.info.apn= "nbiot",
//		.info.cdpIP= "172.16.8.3",
//		.info.coapIP= "leshan.eclipseprojects.io",//"23.97.187.154",//,
//		.info.coapPort= "5683",
//		.info.coapRegisterURI= "/device-register",
//		.info.coapReportingURI= "/device-data-changed",
//		.info.coapFOTAURI= "/FOTA",
//		.info.coapIP2= "23.97.187.154",
//		.info.coapPort2= "5683",
//		.info.coapKeyExchangeURI= "/device-key-exchange",
//		.info.coapMsgReplyURI= "/device-msg-reply",
//		.info.uid= "00000001",

		//.log.tickType= 0,
		//.log.tickMarker.second= 0x01,//format is BCD !
		//.log.tickMarker.minute= 0x01,//format is BCD !
		//.log.tickMarker.hour= 0x01,//format is BCD !
		//.log.tickMarker.date= 0x01,//format is BCD !
		//.log.logTickValue= LOG_TICKVALUE,//how many tick per log
		//.log.nextLogTick= 0x00,//start log from exact time

		//.log.device.currIndex= 0,// 8192,
		//.log.device.currentEEPROMAddress= 0,
		//.log.device.logsInRamCount= 0,
		//.log.device.logsInEEPROMFloorIndex= 0,
		//.log.device.logsInEEPROMCeilingIndex= 0,

		//.log.radio.currIndex= 0,// 8192,
		//.log.radio.currentEEPROMAddress= 0,
		//.log.radio.logsInRamCount= 0,
		//.log.radio.logsInEEPROMFloorIndex= 0,
		//.log.radio.logsInEEPROMCeilingIndex= 0,

		//.log.logIsConfigured= false,
		//.log.contextSaved= false,
		//.log.enableAdHocMeterAlarm= false,

		//.nbiot.exchangeType = 1,//DEFAULT_TRANSACTION_TYPE,
		.nbiot.transmissionTickValue= 8192,//DEFAULT_TRANSMISSION_TICK,//8192,
		.nbiot.nextTransmissionTick= 8192,//DEFAULT_TRANSMISSION_TICK,//8192,
		.nbiot.transmitIndex= 0,//DEFAULT_TRANSMISSION_Index,
		.nbiot.transmittedLogs= 0,
		.nbiot.transmissionTimeout= 20,//DEFAULT_ACTIVE_TIME,
		.nbiot.transmitAttempted= 0,
		.nbiot.activeTime= 20,/*rrc drop experiment no need edrx 120,*/
		.nbiot.periodicTau= (3600* 24),/*one day*/
		.nbiot.edrx= 81920,
		.nbiot.pagingTime= 2560,
		.nbiot.activeIPPortSet= 1,
		.nbiot.attachBackoffPeriod= (6* 60),/*wait time before turn on sara again, cos don't want to spend current searching for network when network down. In minute*/
		.nbiot.radioTxTimeOffset= 0,
		.nbiot.radioRxTimeOffset= 0,
		.nbiot.blerTotalTxBytesOffset= 0,
		.nbiot.blerTotalRxBytesOffset= 0,
		.nbiot.blerTotalTxBlocksOffset= 0,
		.nbiot.blerTotalRxBlocksOffset= 0,
		.nbiot.blerTotalRtxBlocksOffset= 0,
		.nbiot.blerTotalAckNackRxOffset= 0,
		.nbiot.contextSaved= false,
		.nbiot.useStartTime= false,
		.nbiot.startTime= 0,
		.nbiot.idlePeriod= (24* 60),/*in minutes*/
		.nbiot.packetType= 0x12,
		.nbiot.attachCount= 0,
		.nbiot.disattachCount= 0,
		.nbiot.transmitAdHocMeterAlarm= false,
		.nbiot.minRetryDelay= 20, /*min wait 20 seconds if server failed before retry*/
		.nbiot.maxRetryDelay= 360, /*max wait 360 seconds if server failed before retry*/
		.nbiot.waitCereg2= false, /*don't wait fro network search*/
		.nbiot.waitCereg4= false, /*don't wait fro network search*/
		.nbiot.lateReplyTimeout= 0,
		.nbiot.maximumCSQRetry= 15,//15,
		.nbiot.delayBetweenCSQ= 2,
		.nbiot.rrcDroppedDelay= 4,

		.nbiot.lwm2m.enableBootstrap= false,
		.nbiot.lwm2m.serverIP= "leshan.eclipseprojects.io",
		.nbiot.lwm2m.port= 5683,
		.nbiot.lwm2m.endpointName= "mud_urn:imei:867997030045602",
		.nbiot.lwm2m.lifetime= 20,
		.nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_NONE,
		.nbiot.lwm2m.pskId= "mud_urn:imei:867997030045602",
		.nbiot.lwm2m.psk= "30313233343536373839",

		.pulseCntr.offsetPulse= 0,
		.pulseCntr.lastPulse= 0,
		.pulseCntr.literPerPulse= 0.25,

		.pulseCntr.contextSaved= false,

#ifdef WMBUS
		.wmbus.transmissionTickValue= WMBUS_TRANSMISSION_TICK,
		.wmbus.mField= {0x6d,0x1d},
		.wmbus.aField= {0xAF,0x00,0x00,0x00,0x01,0x07},
		.wmbus.linkTimeout= 10000,
		.wmbus.linkFreqAccessCycle= 0x00,

		.wmbus.spirit.devMode= F2_MODE,
		.wmbus.spirit.devType= METER,
		.wmbus.spirit.channel= 0,
#if WMBUS_TEMP_ENC == 1
		.wmbus.spirit.responseTimeMin= 3,//1,//58,/*ms*//*time to delay before opening receving window*/
#else
		.wmbus.spirit.responseTimeMin= 0,/*some time for encryption*/
#endif
		.wmbus.spirit.responseTimeMax= 70,/*ms*/
		.wmbus.spirit.responseTimeTyp= 5,
		.wmbus.spirit.FACDelay= 0,//2000,
		.wmbus.spirit.FACTimeout= 0,//25000,
		.wmbus.spirit.nominalTime= 86400e3,
		.wmbus.spirit.preambleLength= PKT_PREAMBLE_LENGTH_10BYTES,
		.wmbus.spirit.postambleLength= 0,
		.wmbus.spirit.rfPower= 13.0,
		.wmbus.spirit.rxRSSIThreshold= 0,
		.wmbus.spirit.txInterval= 3600,
		.wmbus.spirit.rfOffset= 0/*31*1587*/,//0,
		.wmbus.spirit.rxTimeout= 53,//73,/*ms*//*time to open receive window*/
		.wmbus.spirit.csmode= 1,
		.wmbus.spirit.custDatarate= 2400,
		.wmbus.spirit.csmaEnabled= 0x01,
		.wmbus.spirit.csmaRSSIThreshold= -3,/*for random transmission csma rssi need to be disabled*///-90,
		.wmbus.spirit.csmaOverrideFail= 0x00,
		.wmbus.spirit.csmaCcaPeriod= 0x00,
		.wmbus.spirit.csmaCcaLength= 0x01,
		.wmbus.spirit.csmaMaxNb= 0x01,
		.wmbus.spirit.csmaBuSeed= 0x01,
		.wmbus.spirit.csmaBuPrescaler= 0x01,
		.wmbus.spirit.channelSpace= 20000,
		.wmbus.spirit.configChannelNumber=	20,
		.wmbus.spirit.freqDev= 5.5e3,
		.wmbus.spirit.bandwidth= 20000,

		.wmbus.startTime= 0x000000,
		.wmbus.stopTime= 0x000000,

		.wmbus.transmitIndex= 0,
		.wmbus.contextSaved= false,
		.wmbus.transmittedLogs= 0,
		.wmbus.transmitAttempted= 0,
		.wmbus.transmitFailed= 0,
		.wmbus.transmitBackedOff= 0,
		.wmbus.receiveWindowFrequency= 	1,
#endif

		.nbiot.lwm2m.obj[NBLWOBJ_TYPE_TEMPERATURE]= {
				.id= 3303,
				.version = 1.1,
				.instance= 0,
				.type= NBLWOBJ_TYPE_TEMPERATURE,
				.resourceCount= 7,
				.resource[0]= {
						.id= 5700,
						.type= NBLWOBJ_RESOURCE_TYPE_TEMPERATURE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[1]= {
						.id= 5601,
						.type= NBLWOBJ_RESOURCE_TYPE_MINTEMPERATURE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[2]= {
						.id= 5602,
						.type= NBLWOBJ_RESOURCE_TYPE_MAXTEMPERATURE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[3]= {
						.id= 5603,
						.type= NBLWOBJ_RESOURCE_TYPE_NONE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= -40,
				},
				.resource[4]= {
						.id= 5604,
						.type= NBLWOBJ_RESOURCE_TYPE_NONE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 125,
				},
				.resource[5]= {
						.id= 5701,
						.type= NBLWOBJ_RESOURCE_TYPE_NONE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_STRING,
						.valueS= "C",
				},
				.resource[6]= {
						.id= 5605,
						.type= NBLWOBJ_RESOURCE_TYPE_NONE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_EXECUTE,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_EXECUTABLE,
						.valueE= NBLWOBJ_ResetMinMax,
				},
				/*.resource[7]= {
						.id= 5750,
						.type= NBLWOBJ_RESOURCE_TYPE_NONE,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READWRITE,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_STRING,
						.valueS= "MCU Temperature",
				},
				.resource[8]= {
						.id= 5518,
						.type= NBLWOBJ_RESOURCE_TYPE_TIMESTAMP,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},
				.resource[9]= {
						.id= 6050,
						.type= NBLWOBJ_RESOURCE_TYPE_FRACTIMESTAMP,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueI= 0,
				},
				.resource[10]= {
						.id= 6042,
						.type= NBLWOBJ_RESOURCE_TYPE_QUALITYINDICATOR,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},
				.resource[11]= {
						.id= 6049,
						.type= NBLWOBJ_RESOURCE_TYPE_QUALITYLEVEL,
						.operation= NBLWOBJ_RESOURCE_OPERATION_READ,
						.dataType= NBLWOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},*/
		},

		.sensors.alarm[SENSOR_ALARM_TAMPERCOUNT].sensor= SENSOR_TAMPERCOUNT,
		.sensors.alarm[SENSOR_ALARM_MAGNETTAMPERCOUNT].sensor= SENSOR_MAGNETTAMPERCOUNT,
		.sensors.alarm[SENSOR_ALARM_VOLTAGE].sensor= SENSOR_INTERNAL_VOLTAGE,
		.sensors.alarm[SENSOR_ALARM_TEMPERATURE].sensor= SENSOR_INTERNAL_TEMPERATURE,
		.sensors.alarm[SENSOR_ALARM_CELLCAPACITY].sensor= SENSOR_CELLCAPACITY,
		.sensors.alarm[SENSOR_ALARM_AVECURRENT].sensor= SENSOR_AVECURRENT,
		.sensors.alarm[SENSOR_ALARM_POSITION_X].sensor= SENSOR_POSITION_X,
		.sensors.alarm[SENSOR_ALARM_POSITION_Y].sensor= SENSOR_POSITION_Y,
		.sensors.alarm[SENSOR_ALARM_POSITION_Z].sensor= SENSOR_POSITION_Z,
		.sensors.alarm[SENSOR_ALARM_PIPE_BURST].sensor= SENSOR_PIPE_FLOWRATE,
		.sensors.alarm[SENSOR_ALARM_PIPE_EMPTY].sensor= SENSOR_PIPE_FLOWRATE,
		.sensors.alarm[SENSOR_ALARM_PIPE_LEAK].sensor= SENSOR_PIPE_SLOWFLOWRATE,
		.sensors.alarm[SENSOR_ALARM_PIPE_BACKFLOW].sensor= SENSOR_PIPE_BACKFLOW,
};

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

static uint16_t CFG_GetConfigVersion(uint32_t _eepromAddress)
{
	uint16_t _configVersion= *((__IO uint16_t*)(_eepromAddress+ 4));/*2 bytes len, 5th bytes from top*/

	return _configVersion;
}

static ErrorStatus CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address)
{
	ErrorStatus _status= SUCCESS;
	uint32_t _checksumRead= ((uint32_t*)_address)[0];
	uint32_t _checksumCalculated= CFG_GetChecksum((uint8_t*)(_address+ 4), _length- 4);

	if(_checksumRead== _checksumCalculated)/*check sum is correct*/
	{
		DBG_PrintLine("Checksum OK(%d bytes).", _length);
		for(int i= 0; i< _length; i++)
		{
			_struct[i]= *((__IO uint8_t*)(_address+ (i)));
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
	DBG_Print("System_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 	_eepromAddress); _eepromAddress+= sizeof(System_t);
	DBG_Print("Info_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->info), 		sizeof(Info_t), 		_eepromAddress); _eepromAddress+= sizeof(Info_t);
	DBG_Print("Log_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->log), 		sizeof(Log_t), 		_eepromAddress); _eepromAddress+= sizeof(Log_t);
	DBG_Print("Nbiot_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->nbiot), 	sizeof(Nbiot_t),		_eepromAddress); _eepromAddress+= sizeof(Nbiot_t);
	DBG_Print("PulseCntr_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->pulseCntr), sizeof(PulseCntr_t), 	_eepromAddress); _eepromAddress+= sizeof(PulseCntr_t);
	DBG_Print("Sensors_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->sensors), 	sizeof(Sensors_t), 	_eepromAddress); _eepromAddress+= sizeof(Sensors_t);
	DBG_Print("Diagnostic_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->diagnostic),sizeof(Diagnostic_t), _eepromAddress); _eepromAddress+= sizeof(Diagnostic_t);
	DBG_Print("Failsafe_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(Failsafe_t), 	_eepromAddress); _eepromAddress+= sizeof(Failsafe_t);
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
		_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, *(__IO uint64_t*)_struct);
		_address+= 8;
		_struct+= 8;

		if(HAL_OK!= _status)
		{
			HAL_FLASH_Lock();
			return ERROR;
		}
	}

	HAL_FLASH_Lock();
	return SUCCESS;
}

ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length)
{
	HAL_StatusTypeDef _status;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);

	/*we can only program in double-word aligned, so struct are expected to be double-word aligned*/
	if(0!= (_length% 8))
	{
		return ERROR;
	}

	_length/= 8;

	for(int i= 0; i< _length; i++)
	{
		_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, *(__IO uint64_t*)_writeBuffer);
		_address+= 8;
		_writeBuffer+= 8;
		if(HAL_OK!= _status)
		{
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

ErrorStatus CFG_EraseConfigSector(void)
{
	FLASH_EraseInitTypeDef _eraseInitStruct;
	uint32_t _pageError= 0;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);
	_eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
	_eraseInitStruct.Banks= FLASH_BANK_1;/*only have one bank for stm32l431/433*/
	_eraseInitStruct.Page= (CFG_CONFIG_SECTOR_ADDR- FLASH_BASE)/ FLASH_PAGE_SIZE;
	_eraseInitStruct.NbPages= CFG_CONFIG_SECTOR_SIZE/ FLASH_PAGE_SIZE;

	if(HAL_OK!= HAL_FLASHEx_Erase(&_eraseInitStruct, &_pageError))
	{
		HAL_FLASH_Lock();
		return ERROR;
	}

	HAL_FLASH_Lock();
	return SUCCESS;
}

ErrorStatus CFG_EraseProgramSector(uint8_t _sectorNo)
{
	FLASH_EraseInitTypeDef _eraseInitStruct;
	uint32_t _pageError= 0;
	uint32_t _sectorAddress;

	_sectorAddress= (1== _sectorNo)? CFG_PROGRAM_SECTOR_1_ADDR: CFG_PROGRAM_SECTOR_2_ADDR;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);
	_eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
	_eraseInitStruct.Banks= FLASH_BANK_1;/*only have one bank for stm32l431/433*/
	_eraseInitStruct.Page= (_sectorAddress- FLASH_BASE)/ FLASH_PAGE_SIZE;
	_eraseInitStruct.NbPages= CFG_PROGRAM_SECTOR_SIZE/ FLASH_PAGE_SIZE;

	if(HAL_OK!= HAL_FLASHEx_Erase(&_eraseInitStruct, &_pageError))
	{
		HAL_FLASH_Lock();
		return ERROR;
	}

	HAL_FLASH_Lock();
	return SUCCESS;
}

ErrorStatus CFG_Store(Config_t *_cfg)
{
	ErrorStatus _status;
	uint32_t _eepromAddress= CFG_CONFIG_SECTOR_ADDR;

	//IOCTRL_MainPower_Enable(true);/*IO_PINS_Power_Enable(true)*/;/*when writing to flash it's crucial to have the power on all the time*/
	//LL_mDelay(5);/*untested delay supposedly for power stabilization. this delay is minor compared to writing to eeprom itself*/

	_status= CFG_EraseConfigSector();
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->system), 		sizeof(System_t), 	_eepromAddress); _eepromAddress+= sizeof(System_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->info), 		sizeof(Info_t), 		_eepromAddress); _eepromAddress+= sizeof(Info_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->log), 			sizeof(Log_t), 		_eepromAddress); _eepromAddress+= sizeof(Log_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->nbiot), 		sizeof(Nbiot_t),		_eepromAddress); _eepromAddress+= sizeof(Nbiot_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->pulseCntr), 	sizeof(PulseCntr_t), 	_eepromAddress); _eepromAddress+= sizeof(PulseCntr_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->sensors), 		sizeof(Sensors_t), 	_eepromAddress); _eepromAddress+= sizeof(Sensors_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->diagnostic), 	sizeof(Diagnostic_t), _eepromAddress); _eepromAddress+= sizeof(Diagnostic_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(Failsafe_t), 	_eepromAddress); _eepromAddress+= sizeof(Failsafe_t);

	//IOCTRL_MainPower_Enable(config.misc.powerEnabled);/*IO_PINS_Power_Enable(config.misc.powerEnabled)*/;/*revert back to previous*/

	return _status;
}

ErrorStatus CFG_Load(Config_t *_cfg)
{
	uint8_t _status= SUCCESS;
	uint32_t _address= CFG_CONFIG_SECTOR_ADDR;
	uint16_t _configVersion= CFG_GetConfigVersion(_address);

	CFG_ReadStruct(_cfg, _address);

	if(CFG_DEVICE_CONFIG_VERSION!= _configVersion)
	{
		switch(_configVersion)
		{
			case 0x1006:
				{
					uint8_t _key0[]=
					{	//266DEBF48442A7712B45A46E26FC8634
							0x26, 0x6D, 0xEB, 0xF4, 0x84, 0x42, 0xA7, 0x71,
							0x2B, 0x45, 0xA4, 0x6E, 0x26, 0xFC, 0x86, 0x34
					};
					uint8_t _key1[]={
						//263DEBB48442A7712B45AE6E26F48534
							0x26, 0x3D, 0xEB, 0xB4, 0x84, 0x42, 0xA7, 0x71,
							0x2B, 0x45, 0xAE, 0x6E, 0x26, 0xF4, 0x85, 0x34
					};
					uint8_t _key2[]={
						//C3D981E884D704B8FA4B27B424C6DFC9
							0xc3, 0xd9, 0x81, 0xe8, 0x84, 0xd7, 0x04, 0xb8,
							0xfa, 0x4b, 0x27, 0xb4, 0x24, 0xc6, 0xdf, 0xc9
					};
					uint8_t _key3[]={
						//311C9C8F08CDC98CB65C26EE66DE3896
							0x31, 0x1c, 0x9c, 0x8f, 0x08, 0xcd, 0xc9, 0x8c,
							0xb6, 0x5c, 0x26, 0xee, 0x66, 0xde, 0x38, 0x96
					};
					memcpy(config.system.key0, _key0, 16);
					memcpy(config.system.key1, _key1, 16);
					memcpy(config.system.key2, _key2, 16);
					memcpy(config.system.key3, _key3, 16);
				}

				/*to add more:
			case 0xXXXX://previous config
				{
					//initialize newly added variable
				}
				*/

				/*
				For backward compatibility make sure to adjust the reserve array to match the following size:
				<11-02-20 - 10:57:58>Misc_t: 		Checksum OK(176 bytes).
				<11-02-20 - 10:57:58>Info_t: 		Checksum OK(1096 bytes).
				<11-02-20 - 10:57:58>Rtc_t: 		Checksum OK(76 bytes).
				<11-02-20 - 10:57:58>Log_t: 		Checksum OK(128 bytes).
				<11-02-20 - 10:57:58>Nbiot_t: 	Checksum OK(160 bytes).
				<11-02-20 - 10:57:58>PulseCntr_t: Checksum OK(152 bytes).
				<11-02-20 - 10:57:58>Wmbus_t: 	Checksum OK(216 bytes).
				<11-02-20 - 10:57:58>Ioctrl_t: 	Checksum OK(68 bytes).
				<11-02-20 - 10:57:58>Sensors_t: 	Checksum OK(84 bytes).
				<11-02-20 - 10:57:58>Interface_t: Checksum OK(68 bytes).
				<11-02-20 - 10:57:58>Diagnostic_t:Checksum OK(80 bytes).
				<11-02-20 - 10:57:58>Failsafe_t: 	Checksum OK(68 bytes).

				PLEASE check by enable debug print and check to not get this kind of error:<11-02-20 - 11:05:23>Misc_t: Checksum OK(176 bytes).
				<11-02-20 - 11:05:23>Info_t: 		Checksum OK(1096 bytes).
				<11-02-20 - 11:05:23>Rtc_t: 		Checksum OK(76 bytes).
				<11-02-20 - 11:05:23>Log_t: 		Checksum OK(128 bytes).
				<11-02-20 - 11:05:23>Nbiot_t: 	Checksum FAILED(164 bytes).<--by calculation is correct but compiler alignment need to get into account.
				<11-02-20 - 11:05:23>PulseCntr_t: Checksum FAILED(152 bytes).
				<11-02-20 - 11:05:23>Wmbus_t: 	Checksum FAILED(216 bytes).
				<11-02-20 - 11:05:23>Ioctrl_t: 	Checksum FAILED(68 bytes).
				<11-02-20 - 11:05:23>Sensors_t: 	Checksum FAILED(84 bytes).
				<11-02-20 - 11:05:23>Interface_t: Checksum FAILED(68 bytes).
				<11-02-20 - 11:05:23>Diagnostic_t:Checksum FAILED(80 bytes).
				<11-02-20 - 11:05:23>Failsafe_t: 	Checksum FAILED(68 bytes).
				*/
			break;/*break only on last case.*/

			default:
				_status= ERROR;
				break;
		}
	}

	/*below are parameters that to be loaded not from EEPROM*/
	_cfg->system.configVersion= CFG_DEVICE_CONFIG_VERSION;/*jic config misc same*/
	tfp_sprintf(_cfg->info.fwVersion, "%s.%s.%s", CFG_DEVICE_FIRMWARE_VERSION, CFG_DEVICE_FIRMWARE_VERSION_TECH, CFG_DEVICE_FIRMWARE_VERSION_SHA);
	_cfg->info.hwVersion[strlen(CFG_DEVICE_HARDWARE_VERSION)]= '\0';

	return _status;
}

ErrorStatus CFG_LoadSystem(Config_t *_cfg)
{
	return CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 	CFG_CONFIG_SECTOR_ADDR);
}

