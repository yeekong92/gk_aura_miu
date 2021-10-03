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
		.system.mcuFrequency= 16000000, /*4000000 16000000 48000000 80000000*/
		.system.transmissionType= CFG_TRANSMISSION_NBIOT,
		.system.programStartAddress= 0x8000000,
		.system.programLength= 0x1F800,
		.system.programChecksum= 0x00000000,
		.system.hours= 0x00,
		.system.minutes= 0x00,
		.system.seconds= 0x00,
		.system.weekday= LL_RTC_WEEKDAY_FRIDAY,
		.system.day= 0x18,
		.system.month= LL_RTC_MONTH_JUNE,
		.system.year= 0x21,
		.system.utc= ((8* 60)/ 15),/*UTC+8 in term of 15 minutes*/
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
		//.info.apn= "nbiot",
		//.info.apn= "M2MXNBIOT",
		//.info.apn= "M2MXNBIOT2",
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

		.nbiot.apn= "v-internet",
		.nbiot.pdpAddress= UNINIT_STRING,
		.nbiot.imei= UNINIT_STRING,
		.nbiot.imsi= UNINIT_STRING,
		.nbiot.iccid= UNINIT_STRING,

		.nbiot.modemMode= APPLICATION_ModemMode,
		.nbiot.activeTime= 20,/*rrc drop experiment no need edrx 120,*/
		.nbiot.periodicTau= (3600* 24),/*one day*/
		.nbiot.edrx= 81920,
		.nbiot.pagingTime= 2560,
		.nbiot.delayBetweenCSQ_s= 2,
		.nbiot.maximumCSQRetry= 210,
		.nbiot.restartDelay_ms= HOUR_TO_MILISECONDS(3),//(24* 60* 60* 1000),
		.nbiot.maxUnknwonFailureAllowed= 3,

		/*these RTEs value will be read from modem*/
		.nbiot.rteu32ActiveTime= 0,
		.nbiot.rteu32PeriodicTau= 0,
		.nbiot.rteu32Edrx= 0,
		.nbiot.rteu32PagingTime= 0,

		/*initialize counts to 0*/
		.nbiot.rteu32TransmitAttemptedCount= 0,
		.nbiot.rteu32TransmitFailedCount= 0,
		.nbiot.rteu32AttachCount= 0,
		.nbiot.rteu32DisattachCount= 0,
		.nbiot.rteu32SimNotDetectedCount= 0,

		.nbiot.gkcoap.enabled= true,
		.nbiot.gkcoap.localPort= 56830,/*for bc66 coap AT commands*/
		.nbiot.gkcoap.activeServer= 1,
		.nbiot.gkcoap.server1IP= "223.25.247.73",
		.nbiot.gkcoap.server1Port= 5653,
		.nbiot.gkcoap.server2IP= "223.25.247.73",
		.nbiot.gkcoap.server2Port= 5644,
		.nbiot.gkcoap.serverURI= "/device",
		.nbiot.gkcoap.mode= BC66LINK_COAP_ENCRYPTION_NONE,
		.nbiot.gkcoap.pskId= "",
		.nbiot.gkcoap.psk= "",
		.nbiot.gkcoap.retryBackoffMinMs= 20000,
		.nbiot.gkcoap.retryBackoffMaxMs= 360000,
		.nbiot.gkcoap.retryMax= 3,
		.nbiot.gkcoap.reportStartTime= 0,
		.nbiot.gkcoap.packetType= 0x32,
		.nbiot.gkcoap.reportInterval_ms= HOUR_TO_MILISECONDS(24),
		.nbiot.gkcoap.reportTriggerType= START_TIME_ReportTrigger,
		.nbiot.gkcoap.reportTriggerLogCount= 0,

		.nbiot.lwm2m.enabled= true,
		.nbiot.lwm2m.enableBootstrap= false,
		.nbiot.lwm2m.serverIP= "leshan.eclipseprojects.io", /*"leshan.eclipseprojects.io" "demo.gkmetering.com"*/
		.nbiot.lwm2m.serverPort= 5683,/*5683 5993*/
		.nbiot.lwm2m.endpointName= "mud_urn:imei:867997030045602",
		.nbiot.lwm2m.lifetime= 3600,
		.nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_NONE,
		.nbiot.lwm2m.pskId= "mud_urn:imei:867997030045602",
		.nbiot.lwm2m.psk= "30313233343536373839",
		/*todo: figure out the following init*/
		//.nbiot.lwm2m.obj
		//.nbiot.lwm2m.lwObj

		.pulseCntr.contextSaved= false,
		.pulseCntr.mode= TRACSENS_Mode,
		.pulseCntr.literPerPulse= 0.25,
		.pulseCntr.enableErrorPatternCheck= true,
		.pulseCntr.useCompensatedValue= false,
		.pulseCntr.errorPatternConfirmationCount= 6,

		.pulseCntr.rte32OffsetPulse= 0,
		.pulseCntr.rte32LastPulse= 0,
		.pulseCntr.rteu32ErrorPatternCount= 0,
		.pulseCntr.rtebErrorPatternCompensationStarted= 0,
		.pulseCntr.rteu8ErrorPatternState= 0,
		.pulseCntr.rte32ErrorPatternPreviousPulse= 0,
		.pulseCntr.rtebErrorPatternJustStarted= 0,


		.nbiot.lwm2m.obj[IPSOOBJ_TYPE_TEMPERATURE]= {
				.id= 3303,
				.version = 1.1,
				.instance= 0,
				.type= IPSOOBJ_TYPE_TEMPERATURE,
				.resourceCount= 7,
				.resource[0]= {
						.id= 5700,
						.type= IPSOOBJ_RESOURCE_TYPE_TEMPERATURE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[1]= {
						.id= 5601,
						.type= IPSOOBJ_RESOURCE_TYPE_MINTEMPERATURE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[2]= {
						.id= 5602,
						.type= IPSOOBJ_RESOURCE_TYPE_MAXTEMPERATURE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 0,
				},
				.resource[3]= {
						.id= 5603,
						.type= IPSOOBJ_RESOURCE_TYPE_NONE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= -40,
				},
				.resource[4]= {
						.id= 5604,
						.type= IPSOOBJ_RESOURCE_TYPE_NONE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueF= 125,
				},
				.resource[5]= {
						.id= 5701,
						.type= IPSOOBJ_RESOURCE_TYPE_NONE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_STRING,
						.valueS= "C",
				},
				.resource[6]= {
						.id= 5605,
						.type= IPSOOBJ_RESOURCE_TYPE_NONE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_EXECUTE,
						.observe= false,
						.valueE= IPSOOBJ_ResetMinMax,
				},
				/*.resource[7]= {
						.id= 5750,
						.type= IPSOOBJ_RESOURCE_TYPE_NONE,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READWRITE,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_STRING,
						.valueS= "MCU Temperature",
				},
				.resource[8]= {
						.id= 5518,
						.type= IPSOOBJ_RESOURCE_TYPE_TIMESTAMP,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},
				.resource[9]= {
						.id= 6050,
						.type= IPSOOBJ_RESOURCE_TYPE_FRACTIMESTAMP,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_FLOAT,
						.valueI= 0,
				},
				.resource[10]= {
						.id= 6042,
						.type= IPSOOBJ_RESOURCE_TYPE_QUALITYINDICATOR,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},
				.resource[11]= {
						.id= 6049,
						.type= IPSOOBJ_RESOURCE_TYPE_QUALITYLEVEL,
						.operation= IPSOOBJ_RESOURCE_OPERATION_READ,
						.observe= false,
						.dataType= IPSOOBJ_RESOURCE_DATATYPE_INTEGER,
						.valueI= 0,
				},*/
		},


		.nbiot.lwm2m.lwObj[LWOBJ_OBJ_NAME_WATERFLOWREADINGS]= {
				.type= LWOBJ_TYPE_SEW_READING,
				.id= 10266,
				.version = 1.0,
				.instance= 0,
				.resourceCount= 14,
				{
						{{6000, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*intvl period*/
						{{6001, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*intvl start offset*/
						//{{6002, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_STRING}, false, .value.e= NULL},/*intvl UTC offset*/
						{{6003, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*intvl collection start time*/
						{{6004, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*oldest recorded intvl*/
						{{6005, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*last delivered intvl*/
						{{6006, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*latest recorded intvl*/
						{{6007, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN}, false, .value.b= 0},/*intvl delivery midnight aligned*/
						{{6008, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE}, false, .value.e= LWOBJ_ExecuteResource},/*intvl historical read*/
						{{6009, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE}, false, .value.o= NULL},/*intvl historical read payload*/
						{{6010, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE}, false, .value.e= LWOBJ_ExecuteResource},/*intvl change config*/
						{{6026, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE}, false, .value.e= LWOBJ_ExecuteResource},/*start*/
						{{6027, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE}, false, .value.e= LWOBJ_ExecuteResource},/*stop*/
						{{6028, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*status*/
						{{6029, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE}, false, .value.o= NULL},/*latest payload*/
				}
		},
		.nbiot.lwm2m.lwObj[LWOBJ_OBJ_NAME_HIGHTEMPERATUREALARAM]= {
				.type= LWOBJ_TYPE_SEW_EVENT,
				.id= 10278,
				.version = 1.0,
				.instance= 0,
				.resourceCount= 13,
				{
						{{6011, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 1},/*event type*/
						{{6012, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN}, false, .value.b= 1},/*isRealtime*/
						{{6013, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_BOOLEAN}, false, .value.b= 0},/*alarmIsTriggered*/
						{{6014, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_FLOAT}, false, .value.f= 26.0},/*alarm threshold*/
						{{6015, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},/*greater than or equal to*/
						{{6016, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_FLOAT}, false, .value.f= 25.0},/*alarm clear threshold*/
						{{6017, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 1},/*lesser than or equal to*/
						//{{6018, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.e= NULL},
						//{{6019, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.e= NULL},
						{{6020, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},
						{{6021, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 0},
						{{6022, LWOBJ_RESOURCE_OPERATION_EXECUTE, LWOBJ_RESOURCE_TYPE_NONE}, false, .value.e= LWOBJ_ExecuteResource},/*alarm clear*/
						{{6023, LWOBJ_RESOURCE_OPERATION_READWRITE, LWOBJ_RESOURCE_TYPE_BOOLEAN}, false, .value.b= 0},/*auto clear after delivery*/
						{{6024, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_INTEGER}, false, .value.i= 100},/*event code*/
						{{6025, LWOBJ_RESOURCE_OPERATION_READ, LWOBJ_RESOURCE_TYPE_OPAQUE}, false, .value.o= NULL},
				}
		},


		.sensors.minADCSensorsBackOffPeriod= 30000,

		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].sensor= SENSOR_PBMAGCOUNT,
		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].enabled= true,
		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].thresholdType= SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].threshold= 1,
		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].debouncePeriod= 1,/*1ms debounce*/
		.sensors.alarm[SENSOR_ALARM_PBMAGCOUNT].stayActivePeriod= 1000,/*clear after 1000ms*/

		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].sensor= SENSOR_TAMPERINCOUNT,
		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].enabled= true,
		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].thresholdType= SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].threshold= 1,
		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].debouncePeriod= 1,/*1ms debounce*/
		.sensors.alarm[SENSOR_ALARM_TAMPERINCOUNT].stayActivePeriod= 15000,/*clear after 15000ms*/

		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].sensor= SENSOR_RSTAMPERCOUNT,
		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].enabled= true,
		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].thresholdType= SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].threshold= 1,
		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].debouncePeriod= 1,/*1ms debounce*/
		.sensors.alarm[SENSOR_ALARM_RSTAMPERCOUNT].stayActivePeriod= 15000,/*clear after 15000ms*/

		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].sensor= SENSOR_TILTCOUNT,
		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].enabled= false,
		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].thresholdType= SENSOR_ALARM_THRESHOLD_ABOVE_AND_EQUAL,
		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].threshold= 1,
		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].debouncePeriod= 1,/*1ms debounce*/
		.sensors.alarm[SENSOR_ALARM_TILTCOUNT].stayActivePeriod= 15000,/*clear after 15000ms*/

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

		.sensors.battery.RSense= 0.1,/*in ohm*/
		.sensors.battery.designCapacity= 19.0,/*in Ah*/
		//.sensors.lowThreshold=
		//.sensors.lowDebounce=

		.sensors.flow.samplingPeriod_s= 5,
		.sensors.flow.burstThreshold_m3=(3500/3600.0),
		.sensors.flow.burstSamplingInterval_s= 604800,
		.sensors.flow.noConsumpSamplingInterval_s= 604800,
		.sensors.flow.leakageThreshold_m3= (16/ 3600.0),
		.sensors.flow.leakageSamplingInterval_s= 604800,
		.sensors.flow.backflowThreshold= 60,

		.sensors.position.intArmedThreshold= 0x36,//0x3E/*80 degree*//*region of which 6D interrupt is generated*/
		.sensors.position.intDisarmedThreshold= 0x1F,/*30 degree*//*clearance from threshold of which 6d interrupt of the axis need to be disabled*/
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
	DBG_Print("\r\n\r\n-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-\r\n");
	DBG_Print("System_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 		_eepromAddress); _eepromAddress+= sizeof(System_t);
	DBG_Print("Info_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->info), 		sizeof(Info_t), 		_eepromAddress); _eepromAddress+= sizeof(Info_t);
	DBG_Print("Log_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->log), 		sizeof(Log_t), 			_eepromAddress); _eepromAddress+= sizeof(Log_t);
	DBG_Print("Nbiot_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->nbiot), 	sizeof(Nbiot_t),		_eepromAddress); _eepromAddress+= sizeof(Nbiot_t);
	DBG_Print("PulseCntr_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->pulseCntr), sizeof(PulseCntr_t), 	_eepromAddress); _eepromAddress+= sizeof(PulseCntr_t);
	DBG_Print("Sensors_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->sensors), 	sizeof(Sensors_t), 		_eepromAddress); _eepromAddress+= sizeof(Sensors_t);
	DBG_Print("Diagnostic_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->diagnostic),sizeof(Diagnostic_t), 	_eepromAddress); _eepromAddress+= sizeof(Diagnostic_t);
	DBG_Print("Failsafe_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(Failsafe_t), 	_eepromAddress); _eepromAddress+= sizeof(Failsafe_t);
	DBG_Print("Used: %d out of %d bytes. Remaining: %d bytes.\r\n\r\n", _eepromAddress- CFG_CONFIG_SECTOR_ADDR, CFG_CONFIG_SECTOR_SIZE, CFG_CONFIG_SECTOR_SIZE- (_eepromAddress- CFG_CONFIG_SECTOR_ADDR));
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
		DBG_Print("CFG_WriteProgram: length error\r\n");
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
			DBG_Print("HAL_FLASH_Program: error, _address: %d\r\n", _address);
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

ErrorStatus CFG_EraseProgramSector(uint32_t _sectorStartAddress)
{
	FLASH_EraseInitTypeDef _eraseInitStruct;
	uint32_t _pageError= 0;

	HAL_FLASH_Unlock();
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);
	_eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
	_eraseInitStruct.Banks= FLASH_BANK_1;/*only have one bank for stm32l431/433*/
	_eraseInitStruct.Page= (_sectorStartAddress- FLASH_BASE)/ FLASH_PAGE_SIZE;
	_eraseInitStruct.NbPages= CFG_PROGRAM_SECTOR_SIZE/ FLASH_PAGE_SIZE;

	DBG_Print("_sectorStartAddress: %d.\r\n", _sectorStartAddress);
	DBG_Print("_eraseInitStruct.TypeErase: %d.\r\n", _eraseInitStruct.TypeErase);
	DBG_Print("_eraseInitStruct.Banks: %d.\r\n", _eraseInitStruct.Banks);
	DBG_Print("_eraseInitStruct.Page: %d.\r\n", _eraseInitStruct.Page);
	DBG_Print("_eraseInitStruct.NbPages: %d.\r\n", _eraseInitStruct.NbPages);
	if(HAL_OK!= HAL_FLASHEx_Erase(&_eraseInitStruct, &_pageError))
	{
		DBG_Print("HAL_FLASHEx_Erase Error.\r\n");
		HAL_FLASH_Lock();
		return ERROR;
	}

	HAL_FLASH_Lock();
	DBG_Print("HAL_FLASHEx_Erase Success.\r\n");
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

	if(CFG_CONFIG_VERSION!= _configVersion)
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
	_cfg->system.configVersion= CFG_CONFIG_VERSION;/*jic config misc same*/
	sprintf(_cfg->info.fwVersion, "%s.%s.%s-%s", CFG_DEVICE_FIRMWARE_VERSION, CFG_DEVICE_FIRMWARE_VERSION_TECH, CFG_DEVICE_FIRMWARE_VERSION_SHA, CFG_DEVICE_BANK_NO);
	_cfg->info.hwVersion[strlen(CFG_DEVICE_HARDWARE_VERSION)]= '\0';

#if BANK_NUMBER== 2
	_cfg->system.programSector= CFG_PROGRAM_SECTOR_2;
	_cfg->system.programStartAddress= CFG_PROGRAM_SECTOR_2_ADDR;
#else
	_cfg->system.programSector= CFG_PROGRAM_SECTOR_1;
	_cfg->system.programStartAddress= CFG_PROGRAM_SECTOR_1_ADDR;
#endif

	_cfg->nbiot.delayBetweenCSQ_s= 2;
	_cfg->nbiot.maximumCSQRetry= MINUTE_TO_SECONDS(10)/ _cfg->nbiot.delayBetweenCSQ_s;//MINUTE_TO_SECONDS(10)/ _cfg->nbiot.delayBetweenCSQ_s;
	_cfg->nbiot.restartDelay_ms= HOUR_TO_MILISECONDS(12);
	_cfg->nbiot.gkcoap.reportInterval_ms= HOUR_TO_MILISECONDS(12);
	_cfg->nbiot.gkcoap.packetType= 0x32;
	_cfg->log.device.startMarker.date= 0xFF;
	_cfg->log.device.startMarker.hour= 0xFF;
	_cfg->log.device.startMarker.minute= 0xFF;
	_cfg->log.device.startMarker.second= 0xFF;
	_cfg->log.device.tickType= Hour;
	_cfg->log.device.tickSize= 1;


	_cfg->nbiot.lwm2m.lifetime= 60;

//	{
//		memcpy(_cfg->nbiot.gkcoap.server1IP, "223.25.247.73", 14);
//		_cfg->nbiot.gkcoap.server1Port= 5653;
//		#define KEY2_NEW { 0xc3, 0xd9, 0x81, 0xe8, 0x84, 0xd7, 0x04, 0xb8, 0xfa, 0x4b, 0x27, 0xb4, 0x24, 0xc6, 0xdf, 0xc9 }//C3D981E884D704B8FA4B27B424C6DFC9
//		#define KEY3_NEW { 0x31, 0x1c, 0x9c, 0x8f, 0x08, 0xcd, 0xc9, 0x8c, 0xb6, 0x5c, 0x26, 0xee, 0x66, 0xde, 0x38, 0x96 }//311C9C8F08CDC98CB65C26EE66DE3896
//		uint8_t _key2[]= KEY2_NEW;
//		uint8_t _key3[]= KEY3_NEW;
//		memcpy(config.system.key2, _key2, 16);
//		memcpy(config.system.key3, _key3, 16);
//	}

//	_cfg->nbiot.delayBetweenCSQ_s= 2;
//	_cfg->nbiot.maximumCSQRetry= MINUTE_TO_SECONDS(10)/ _cfg->nbiot.delayBetweenCSQ_s;
//	_cfg->nbiot.restartDelay_ms= MINUTE_TO_MILISECONDS(12);
//	_cfg->nbiot.gkcoap.reportInterval_ms= MINUTE_TO_MILISECONDS(3);
//	_cfg->log.device.startMarker.date= 0xFF;
//	_cfg->log.device.startMarker.hour= 0xFF;
//	_cfg->log.device.startMarker.minute= 0xFF;
//	_cfg->log.device.startMarker.second= 0xFF;
//	_cfg->log.device.tickType= Second;
//	_cfg->log.device.tickSize= 4;

//	memcpy(_cfg->nbiot.gkcoap.server1IP, "110.74.177.201", 15);
//	_cfg->nbiot.gkcoap.server1Port= 5693;
//	#define KEY2_OLD { 0x26, 0x78, 0xEB, 0xF4, 0x84, 0x42, 0xB4, 0x71, 0x2B, 0xDE, 0xA4, 0x6E, 0x89, 0xFC, 0x86, 0x34 }//2678EBF48442B4712BDEA46E89FC8634
//	#define KEY3_OLD { 0x33, 0x78, 0xE9, 0xF4, 0x84, 0x42, 0x34, 0x71, 0x27, 0xDE, 0x34, 0x6E, 0x8b, 0xFC, 0x82, 0x34 }//3378E9F48442347127DE346E8BFC8234
//	uint8_t _key2[]= KEY2_OLD;
//	uint8_t _key3[]= KEY3_OLD;
//	memcpy(config.system.key2, _key2, 16);
//	memcpy(config.system.key3, _key3, 16);

	return _status;
}

ErrorStatus CFG_LoadSystem(Config_t *_cfg)
{
	return CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 	CFG_CONFIG_SECTOR_ADDR);
}

