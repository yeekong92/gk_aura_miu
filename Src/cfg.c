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

static uint16_t 	CFG_GetConfigVersion(uint32_t _eepromAddress);
static ErrorStatus 	CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);
static void 		CFG_ReadStruct(Config_t *_cfg, uint32_t _eepromAddress);
static ErrorStatus 	CFG_WriteStruct(uint8_t *_struct, uint16_t _length, uint32_t _address);

Config_t config= {
		.flash.configVersion= CFG_CONFIG_VERSION,
		.flash.useDefaultConfig= false,
		.flash.type= APP1_APP2_CFG_FlashType,

#if PARTITION== 2
		.flash.partition= PARTITION_2_FlashPartition,
		.flash.partitionStartAddress= CFG_PARTITION_2_ADDR,
#else
		.flash.partition= PARTITION_1_FlashPartition,
		.flash.partitionStartAddress= CFG_PARTITION_1_ADDR,
#endif
		.flash.partitionLength= CFG_PARTITION_SIZE,
		.flash.partitionChecksum= 0x00000000,
		.flash.failsafeWordA= FAILSAVE_CFG_WORD_A,

		.system.checksum= 0x09abcdef,
		.system.mcuFrequency= 16000000, /*4000000 16000000 48000000 80000000*/
		.system.transmissionType= NBIOT_Transmission,
		.system.hours= 0x00,
		.system.minutes= 0x00,
		.system.seconds= 0x00,
		.system.weekday= LL_RTC_WEEKDAY_TUESDAY,
		.system.day= 0x12,
		.system.month= LL_RTC_MONTH_OCTOBER,
		.system.year= 0x21,
		.system.utc= ((8* 60)/ 15),/*UTC+8 in term of 15 minutes*/
		.system.key.master= CFG_KEYS_KEY_MASTER,
		.system.key.cfg.prod= CFG_KEYS_KEY_CFG_PROD,
		.system.key.cfg.dev= CFG_KEYS_KEY_CFG_DEV,
		.system.key.cfg.user= CFG_KEYS_KEY_CFG_USER,
		.system.key.opr.a= CFG_KEYS_KEY_OPR_A,
		.system.key.opr.b= CFG_KEYS_KEY_OPR_B,
		.system.fwVersion= CFG_DEVICE_FIRMWARE_VERSION,
		.system.hwVersion= CFG_DEVICE_HARDWARE_VERSION,
		.system.mfcDate= EMPTY_STRING,
		.system.uid= "00000001",
		.system.serialNo= EMPTY_STRING,
		.system.name= NAME_STRING,
		.system.address= EMPTY_STRING,
		.system.note= EMPTY_STRING,
		.system.meterSerialNo= EMPTY_STRING,
		.system.meterModel= 0,
		.system.latitude= 0,
		.system.longitude= 0,
		.system.rteDisableSleep= false,
		.system.rteSysTick= 0,
		.system.rteSysRequest= NONE_SysRequest,
		.system.rteIsNFCEHMode= false,
		.system.rteHardShutdownTime= 0,

		.log.device.contextSaved= false,
		.log.device.logConfigured= false,
		.log.device.deviceLogEnabled= false,
		.log.device.tamperLogEnabled= false,
		.log.device.tickType= HOUR_TickType,
		.log.device.tickSize= 1,
		.log.device.startType= WAITSTARTTIME_StartType,
		.log.device.startMarker.second= 0x00,/*in BCD*/
		.log.device.startMarker.minute= 0x00,/*in BCD*/
		.log.device.startMarker.hour= 0x00,/*in BCD*/
		.log.device.startMarker.date= 0xFF,/*in BCD*/
		.log.device.rte.nextTick= 1,
		.log.device.rte.currentEEPROMAddress= 0,
		.log.device.rte.logsInEEPROMFloorIndex= 0,
		.log.device.rte.logsInEEPROMCeilingIndex= 0,
		.log.device.rte.logCount= 0,
		.log.device.rte.periodicLogCount= 0,
		.log.device.rte.tamperLogCount= 0,
		.log.device.rte.currentLogTimestamp= 0,

		//.log.radio.currIndex= 0,// 8192,
		//.log.radio.currentEEPROMAddress= 0,
		//.log.radio.logsInRamCount= 0,
		//.log.radio.logsInEEPROMFloorIndex= 0,
		//.log.radio.logsInEEPROMCeilingIndex= 0,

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
		.nbiot.rteActiveTime= 0,
		.nbiot.rtePeriodicTau= 0,
		.nbiot.rteEdrx= 0,
		.nbiot.rtePagingTime= 0,
		.nbiot.rteTransmitAttemptedCount= 0,
		.nbiot.rteTransmitFailedCount= 0,
		.nbiot.rteAttachCount= 0,
		.nbiot.rteDisattachCount= 0,
		.nbiot.rteSimNotDetectedCount= 0,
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
		.nbiot.lwm2m.serverPort= 5683,/*5683 5684(psk) 5783(bootstrap) 5784(bootstrap-PSK)*/
		.nbiot.lwm2m.endpointName= "mud_urn:imei:867997030045602",
		.nbiot.lwm2m.lifetime= 3600,
		.nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_PSK, /*BC66LINK_LWM2M_SECURITY_MODE_NONE BC66LINK_LWM2M_SECURITY_MODE_PSK*/
		.nbiot.lwm2m.pskId= "867997030045602",
		.nbiot.lwm2m.psk= "00112233445566778899AABBCCDDEEFF",
		.nbiot.lwm2m.lwObj[SOFTWARE_MANAGEMENT_ObjName]= {
				.type= SWMGT_ObjType,
				.id= 9,
				.version = 1.0,
				.instance= FOTA_SwMgtInstance,
				.resourceCount= MAX_SwMgtResource,
				{
						{.attr= {PKG_NAME_SwMgtResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {PKG_VERSION_SwMgtResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {FILLER0_SwMgtResource,  READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {PACKAGE_URI_SwMgtResource, WRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {INSTALL_SwMgtResource, EXECUTE_ResourceOperation, NONE_ResourceType}, .observe= false, .notify= false},
						{.attr= {FILLER1_SwMgtResource,  READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {UNINSTALL_SwMgtResource, EXECUTE_ResourceOperation, NONE_ResourceType}, .observe= false, .notify= false},
						{.attr= {UPDATE_STATE_SwMgtResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {FILLER2_SwMgtResource,  READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {UPDATE_RESULT_SwMgtResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {ACTIVATE_SwMgtResource, EXECUTE_ResourceOperation, NONE_ResourceType}, .observe= false, .notify= false},
						{.attr= {DEACTIVATE_SwMgtResource, EXECUTE_ResourceOperation, NONE_ResourceType}, .observe= false, .notify= false},
						{.attr= {ACTIVATION_STATE_SwMgtResource, READ_ResourceOperation, BOOLEAN_ResourceType}, .observe= false, .notify= false},
				},
				.placeHolder.swMgt.uri= "",
		},
		.nbiot.lwm2m.lwObj[PRACT_METER_READING_ObjName]= {
				.type= PRACT_ObjType,
				.id= 10376,
				.version = 1.0,
				.instance= METER_READING_PractInstance,
				.resourceCount= MAX_PractResource,
				{
						{.attr= {NAME_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {DESC_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {SETTINGS_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 240},
						{.attr= {RUN_PERIOD_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10000},
						{.attr= {RECORD_PractResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
						{.attr= {RECORD_HEAD_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {RECORD_TAIL_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {RECORD_READ_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
						{.attr= {RECORD_DISPATCH_START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
						{.attr= {RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 2400},
				},
				.rte.prAct.log.partition= M95M01_PARTITION_DEVICELOG,
				.rte.prAct.log.head= 0,
				.rte.prAct.log.elementCount= 0,
				.rte.prAct.log.elementMax= PRACT_CFG_RECORD_RESOURCE_MAX_COUNT,
				.rte.prAct.log.elementSize= sizeof(PRACT_Record_t),
				.placeHolder.prAct.settings= PRACT_CFG_SETTINGS_RESOURCE_DEFAULT,
				.placeHolder.prAct.startMask= "----------00",
				.placeHolder.prAct.recordDispatchStartMask= "----------00",
		},
//		.nbiot.lwm2m.lwObj[PRACT_BATTERY_LEVEL_ObjName]= {
//				.type= PRACT_ObjType,
//				.id= 10376,
//				.version = 1.0,
//				.instance= BATTERY_LEVEL_PractInstance,
//				.resourceCount= MAX_PractResource,
//				{
//						{.attr= {NAME_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {DESC_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {SETTINGS_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{.attr= {RUN_PERIOD_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 61},
//						{.attr= {RECORD_PractResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_HEAD_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_TAIL_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_READ_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 65},
//				},
//				.rte.prAct.log.partition= M95M01_PARTITION_DEVICELOG,
//				.rte.prAct.log.head= 0,
//				.rte.prAct.log.elementCount= 0,
//				.rte.prAct.log.elementMax= PRACT_CFG_RECORD_RESOURCE_MAX_COUNT,
//				.rte.prAct.log.elementSize= sizeof(PRACT_Record_t),
//				.placeHolder.prAct.settings= PRACT_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.prAct.startMask= "---------200",
//				.placeHolder.prAct.recordDispatchStartMask= "---------200",
//		},
//		.nbiot.lwm2m.lwObj[PRACT_NETWORK_STATUS_ObjName]= {
//				.type= PRACT_ObjType,
//				.id= 10376,
//				.version = 1.0,
//				.instance= NETWORK_STATUS_PractInstance,
//				.resourceCount= MAX_PractResource,
//				{
//						{.attr= {NAME_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {DESC_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {SETTINGS_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{.attr= {RUN_PERIOD_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 61},
//						{.attr= {RECORD_PractResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_HEAD_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_TAIL_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_READ_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 65},
//				},
//				.rte.prAct.log.partition= M95M01_PARTITION_DEVICELOG,
//				.rte.prAct.log.head= 0,
//				.rte.prAct.log.elementCount= 0,
//				.rte.prAct.log.elementMax= PRACT_CFG_RECORD_RESOURCE_MAX_COUNT,
//				.rte.prAct.log.elementSize= sizeof(PRACT_Record_t),
//				.placeHolder.prAct.settings= PRACT_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.prAct.startMask= "---------200",
//				.placeHolder.prAct.recordDispatchStartMask= "---------200",
//		},
//		.nbiot.lwm2m.lwObj[PRACT_RESERVE_ObjName]= {
//				.type= PRACT_ObjType,
//				.id= 10376,
//				.version = 1.0,
//				.instance= RESERVE_STATUS_PractInstance,
//				.resourceCount= MAX_PractResource,
//				{
//						{.attr= {NAME_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {DESC_PractResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {SETTINGS_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{.attr= {RUN_PERIOD_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 61},
//						{.attr= {RECORD_PractResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_HEAD_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_TAIL_PractResource, READ_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_READ_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_START_MASK_PractResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{.attr= {RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 65},
//				},
//				.rte.prAct.log.partition= M95M01_PARTITION_DEVICELOG,
//				.rte.prAct.log.head= 0,
//				.rte.prAct.log.elementCount= 0,
//				.rte.prAct.log.elementMax= PRACT_CFG_RECORD_RESOURCE_MAX_COUNT,
//				.rte.prAct.log.elementSize= sizeof(PRACT_Record_t),
//				.placeHolder.prAct.settings= PRACT_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.prAct.startMask= "---------200",
//				.placeHolder.prAct.recordDispatchStartMask= "---------200",
//		},
//		.nbiot.lwm2m.lwObj[DTMON_TAMPER_ObjName]= {
//				.type= DTMON_ObjType,
//				.id= 10377,
//				.version = 1.0,
//				.instance= TAMPER_DtmonInstance,
//				.resourceCount= MAX_DtmonResource,
//				{
//						{{NAME_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DESC_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SETTINGS_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DATA_DtmonResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_START_MASK_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_INTERVAL_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{{SAMPLING_RUN_PERIOD_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 62},
//						{{REFERENCE_A_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_A_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_B_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_B_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_C_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_C_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{RESULTS_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//				},
//				.rte.dtMon.log.partition= M95M01_PARTITION_RADIOLOG,
//				.rte.dtMon.log.head= 0,
//				.rte.dtMon.log.elementCount= 0,
//				.rte.dtMon.log.elementMax= DTMON_CFG_RESULTS_RESOURCE_MAX_COUNT,
//				.rte.dtMon.log.elementSize= sizeof(DTMON_Result_t),
//				.rte.dtMon.resultIndex= 0,
//				.rte.dtMon.prevResultValue= 0,
//				.placeHolder.dtMon.settings= DTMON_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.samplingStartMask= "---------200",//DTMON_CFG_START_MASK_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceA= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceB= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceC= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//		},
//		.nbiot.lwm2m.lwObj[DTMON_BATTERY_CAPACITY_ObjName]= {
//				.type= DTMON_ObjType,
//				.id= 10377,
//				.version = 1.0,
//				.instance= BATTERY_CAPACITY_DtmonInstance,
//				.resourceCount= MAX_DtmonResource,
//				{
//						{{NAME_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DESC_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SETTINGS_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DATA_DtmonResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_START_MASK_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_INTERVAL_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{{SAMPLING_RUN_PERIOD_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 62},
//						{{REFERENCE_A_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_A_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_B_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_B_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_C_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_C_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{RESULTS_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//				},
//				.rte.dtMon.log.partition= M95M01_PARTITION_RADIOLOG,
//				.rte.dtMon.log.head= 0,
//				.rte.dtMon.log.elementCount= 0,
//				.rte.dtMon.log.elementMax= DTMON_CFG_RESULTS_RESOURCE_MAX_COUNT,
//				.rte.dtMon.log.elementSize= sizeof(DTMON_Result_t),
//				.rte.dtMon.resultIndex= 0,
//				.rte.dtMon.prevResultValue= 0,
//				.placeHolder.dtMon.settings= DTMON_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.samplingStartMask= "---------200",//DTMON_CFG_START_MASK_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceA= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceB= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceC= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//		},
//		.nbiot.lwm2m.lwObj[DTMON_LOW_FLOW_ObjName]= {
//				.type= DTMON_ObjType,
//				.id= 10377,
//				.version = 1.0,
//				.instance= LOW_FLOW_DtmonInstance,
//				.resourceCount= MAX_DtmonResource,
//				{
//						{{NAME_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DESC_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SETTINGS_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DATA_DtmonResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_START_MASK_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_INTERVAL_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{{SAMPLING_RUN_PERIOD_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 62},
//						{{REFERENCE_A_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_A_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_B_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_B_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_C_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_C_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{RESULTS_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//				},
//				.rte.dtMon.log.partition= M95M01_PARTITION_RADIOLOG,
//				.rte.dtMon.log.head= 0,
//				.rte.dtMon.log.elementCount= 0,
//				.rte.dtMon.log.elementMax= DTMON_CFG_RESULTS_RESOURCE_MAX_COUNT,
//				.rte.dtMon.log.elementSize= sizeof(DTMON_Result_t),
//				.rte.dtMon.resultIndex= 0,
//				.rte.dtMon.prevResultValue= 0,
//				.placeHolder.dtMon.settings= DTMON_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.samplingStartMask= "---------200",//DTMON_CFG_START_MASK_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceA= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceB= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceC= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//		},
//		.nbiot.lwm2m.lwObj[DTMON_REVERSE_FLOW_ObjName]= {
//				.type= DTMON_ObjType,
//				.id= 10377,
//				.version = 1.0,
//				.instance= REVERSE_FLOW_DtmonInstance,
//				.resourceCount= MAX_DtmonResource,
//				{
//						{{NAME_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DESC_DtmonResource, READ_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SETTINGS_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{DATA_DtmonResource, READ_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_START_MASK_DtmonResource, READWRITE_ResourceOperation, STRING_ResourceType}, .observe= false, .notify= false},
//						{{SAMPLING_INTERVAL_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 10},
//						{{SAMPLING_RUN_PERIOD_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false, .value.integer= 62},
//						{{REFERENCE_A_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_A_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_B_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_B_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{REFERENCE_C_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//						{{COMPARISON_C_DtmonResource, READWRITE_ResourceOperation, INTEGER_ResourceType}, .observe= false, .notify= false},
//						{{RESULTS_DtmonResource, READWRITE_ResourceOperation, OPAQUE_ResourceType}, .observe= false, .notify= false},
//				},
//				.rte.dtMon.log.partition= M95M01_PARTITION_RADIOLOG,
//				.rte.dtMon.log.head= 0,
//				.rte.dtMon.log.elementCount= 0,
//				.rte.dtMon.log.elementMax= DTMON_CFG_RESULTS_RESOURCE_MAX_COUNT,
//				.rte.dtMon.log.elementSize= sizeof(DTMON_Result_t),
//				.rte.dtMon.resultIndex= 0,
//				.rte.dtMon.prevResultValue= 0,
//				.placeHolder.dtMon.settings= DTMON_CFG_SETTINGS_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.samplingStartMask= "---------200",//DTMON_CFG_START_MASK_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceA= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceB= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//				.placeHolder.dtMon.referenceC= DTMON_CFG_DATA_REF_RESOURCE_DEFAULT,
//		},

		.pulser.contextSaved= false,
		.pulser.mode= TRACSENS_Mode,
		.pulser.literPerPulse= 0.25,
		.pulser.enableErrorPatternCheck= true,
		.pulser.useCompensatedValue= false,
		.pulser.errorPatternConfirmationCount= 6,
		.pulser.rteOffsetPulse= 0,
		.pulser.rteLastPulse= 0,
		.pulser.rteErrorPatternCount= 0,
		.pulser.rteErrorPatternCompensationStarted= 0,
		.pulser.rteErrorPatternState= 0,
		.pulser.rteErrorPatternPreviousPulse= 0,
		.pulser.rteErrorPatternJustStarted= 0,

		.sensors.minADCSensorsBackOffPeriod= 30000,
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

		.alarm.backOffPeriod_ms= 60000,
		.alarm.object[PBMAGCOUNT_Alarm]= 	{true, PBMAGCOUNT_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[TAMPERINCOUNT_Alarm]= {true, TAMPERINCOUNT_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[RSTAMPERCOUNT_Alarm]= {true, RSTAMPERCOUNT_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[VOLTAGE_Alarm]= 		{true, INTERNAL_VOLTAGE_Sensor, 	ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[TEMPERATURE_Alarm]= 	{true, INTERNAL_TEMPERATURE_Sensor, ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[CELLCAPACITY_Alarm]= 	{true, CELLCAPACITY_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[AVECURRENT_Alarm]= 	{true, AVECURRENT_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[POSITION_X_Alarm]= 	{true, POSITION_X_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[POSITION_Y_Alarm]= 	{true, POSITION_Y_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[POSITION_Z_Alarm]= 	{true, POSITION_Z_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[TILTCOUNT_Alarm]= 	{true, TILTCOUNT_Sensor, 			ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[PIPE_BURST_Alarm]= 	{true, PIPE_FLOWRATE_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[PIPE_EMPTY_Alarm]= 	{true, PIPE_FLOWRATE_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[PIPE_LEAK_Alarm]= 	{true, PIPE_BACKFLOW_Sensor, 		ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},
		.alarm.object[PIPE_BACKFLOW_Alarm]= {true, INTERNAL_VOLTAGE_Sensor, 	ABOVE_AND_EQUAL_AlarmThreshold, 1, AND_AlarmThreshold, NONE_AlarmThreshold, 0, 1, 15000},

		.diagnostic.rteLogHeadIndex= 0,
		.diagnostic.rteLogTailIndex= 0,
		.diagnostic.rteLogReadIndex= 0,
		.diagnostic.rteHardfaultRebootCount= 0,
		.diagnostic.rteFailsafeRebootCount= 0,
		.diagnostic.rtePVDRebootCount= 0,
		.diagnostic.rteBORCount= 0,
		.diagnostic.rteWatchdogRebootCount= 0,
		.diagnostic.rteShutdownCount= 0,
		.diagnostic.rteRebootCount= 0,
		.diagnostic.rteVRefDippedCount= 0,
		.diagnostic.rteNbModemSelfResetCount= 0,

		.failsafe.failsafeWordB= FAILSAVE_CFG_WORD_B,
		.failsafe.SWDGTimeout_ms= 25000,//25000,/*IWDG will force reset maximum at about 32sec, SWDG must timeout before that so that we can save config */
		.failsafe.IWDGEnable= true,
		.failsafe.IWDGPrescaler= LL_IWDG_PRESCALER_256,
		.failsafe.IWDGReloadCounter= 0x0FFF,
		.failsafe.WWDGEnable= false,
		.failsafe.WWDGPrescaler= LL_WWDG_PRESCALER_8,
		.failsafe.WWDGWindow= 0x7E,
		.failsafe.PVDEnable= true,
		.failsafe.PVDLevel= PWR_PVDLEVEL_1,
		.failsafe.BORLevel= OB_BOR_LEVEL_1,
		.failsafe.periodicStoreInterval_s= 3600,
		.failsafe.resetLog= {0},
		.failsafe.rteResetLogCounter= 0,
		.failsafe.rtePC= 0,
		.failsafe.rteResetFlags= 0,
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

static bool CFG_GetUseDefaultConfigFlag(uint32_t _eepromAddress)
{
	uint8_t _flag= *((__IO uint8_t*)(_eepromAddress+ 6));/*2 bytes len, 7th bytes from top*/

	return (_flag== 0)? false: true;
}

static ErrorStatus CFG_ReadSingleStruct(uint8_t *_struct, uint16_t _length, uint32_t _address)
{
	if(true== FAILSAFE_CFG_IsCorrupted())
	{
 		DBG_Print("Config Corrupted.\r\n");
		return ERROR;
	}

	ErrorStatus _status= SUCCESS;
	uint32_t _checksumRead= ((uint32_t*)_address)[0];
	uint32_t _checksumCalculated= CFG_GetChecksum((uint8_t*)(_address+ 4), _length- 4);

	if(_checksumRead== _checksumCalculated)/*check sum is correct*/
	{
		DBG_PrintLine("Checksum OK(%d bytes).", _length);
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
	DBG_Print("Flash_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->flash), 	sizeof(Flash_t), 		_eepromAddress); _eepromAddress+= sizeof(Flash_t);
	DBG_Print("System_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->system), 	sizeof(System_t), 		_eepromAddress); _eepromAddress+= sizeof(System_t);
	DBG_Print("Log_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->log), 		sizeof(Log_t), 			_eepromAddress); _eepromAddress+= sizeof(Log_t);
	DBG_Print("Nbiot_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->nbiot), 	sizeof(Nbiot_t),		_eepromAddress); _eepromAddress+= sizeof(Nbiot_t);
	DBG_Print("PulseCntr_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->pulser), sizeof(Pulser_t), 	_eepromAddress); _eepromAddress+= sizeof(Pulser_t);
	DBG_Print("Sensors_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->sensors), 	sizeof(Sensors_t), 		_eepromAddress); _eepromAddress+= sizeof(Sensors_t);
	DBG_Print("Alarm_t: ");			CFG_ReadSingleStruct((uint8_t *)&(_cfg->alarm), 	sizeof(Alarm_t), 		_eepromAddress); _eepromAddress+= sizeof(Alarm_t);
	DBG_Print("Diagnostic_t: ");	CFG_ReadSingleStruct((uint8_t *)&(_cfg->diagnostic),sizeof(Diagnostic_t), 	_eepromAddress); _eepromAddress+= sizeof(Diagnostic_t);
	DBG_Print("Failsafe_t: ");		CFG_ReadSingleStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(Failsafe_t), 	_eepromAddress); _eepromAddress+= sizeof(Failsafe_t);
	DBG_Print("Used: %d out of %d bytes. Remaining: %d bytes.\r\n\r\n", _eepromAddress- CFG_PARTITION_CONFIG_ADDR, CFG_PARTITION_CONFIG_SIZE, CFG_PARTITION_CONFIG_SIZE- (_eepromAddress- CFG_PARTITION_CONFIG_ADDR));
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
			DBG_Print("CFG_WriteStruct: error, _address: %d\r\n", _address);
			HAL_FLASH_Lock();
			return ERROR;
		}
	}

	HAL_FLASH_Lock();
	return SUCCESS;
}

ErrorStatus CFG_WriteProgram(uint32_t _address, uint8_t *_writeBuffer, uint16_t _length)
{
	HAL_StatusTypeDef _status= ERROR;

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
		__IO uint64_t _data;
		memcpy(&_data, _writeBuffer, sizeof(uint64_t));
		_status= HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, _address, _data);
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
	DBG_Print("HAL_FLASHEx_Erase Success.\r\n");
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
	//LL_mDelay(5);/*untested delay supposedly for power stabilization. this delay is minor compared to writing to eeprom itself*/

	_status= CFG_ErasePartition(PARTITION_CONFIG_FlashPartition);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->flash), 		sizeof(Flash_t), 		_eepromAddress); _eepromAddress+= sizeof(Flash_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->system), 		sizeof(System_t), 		_eepromAddress); _eepromAddress+= sizeof(System_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->log), 			sizeof(Log_t), 			_eepromAddress); _eepromAddress+= sizeof(Log_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->nbiot), 		sizeof(Nbiot_t),		_eepromAddress); _eepromAddress+= sizeof(Nbiot_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->pulser), 		sizeof(Pulser_t), 		_eepromAddress); _eepromAddress+= sizeof(Pulser_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->sensors), 		sizeof(Sensors_t), 		_eepromAddress); _eepromAddress+= sizeof(Sensors_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->alarm), 		sizeof(Alarm_t), 		_eepromAddress); _eepromAddress+= sizeof(Alarm_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->diagnostic), 	sizeof(Diagnostic_t), 	_eepromAddress); _eepromAddress+= sizeof(Diagnostic_t);
	_status|= CFG_WriteStruct((uint8_t *)&(_cfg->failsafe), 	sizeof(Failsafe_t), 	_eepromAddress); _eepromAddress+= sizeof(Failsafe_t);

	//IOCTRL_MainPower_Enable(config.misc.powerEnabled);/*IO_PINS_Power_Enable(config.misc.powerEnabled)*/;/*revert back to previous*/
	//LL_mDelay(2000);

	return _status;
}

ErrorStatus CFG_Load(Config_t *_cfg)
{
	uint8_t _status= SUCCESS;
	uint32_t _address= CFG_PARTITION_CONFIG_ADDR;
	uint16_t _configVersion= config.flash.configVersion;

	if(true== config.flash.useDefaultConfig)
	{
		return _status;
	}

	CFG_ReadStruct(_cfg, _address);

	if(CFG_CONFIG_VERSION!= _configVersion)
	{
		switch(_configVersion)
		{
			case 0x0001:
				{
				}

				/*to add more:
			case 0xXXXX://previous config
				{
					//initialize newly added variable
				}
				*/

				/*
				For backward compatibility make sure to adjust the reserve array to match the following size:
				19:00:38: System_t: Checksum OK(240 bytes).
				19:00:38: Info_t: Checksum OK(656 bytes).
				19:00:38: Log_t: Checksum OK(328 bytes).
				19:00:38: Nbiot_t: Checksum OK(3096 bytes).
				19:00:38: PulseCntr_t: Checksum OK(168 bytes).
				19:00:38: Sensors_t: Checksum OK(600 bytes).
				19:00:38: Diagnostic_t: Checksum OK(152 bytes).
				19:00:38: Failsafe_t: Checksum OK(136 bytes).
				19:00:38: Used: 5376 out of 8192 bytes. Remaining: 2816 bytes.
				*/
			break;/*break only on last case.*/

			default:
				_status= ERROR;
				break;
		}
	}

	/*below are parameters that to be loaded not from EEPROM*/
	_cfg->flash.configVersion= CFG_CONFIG_VERSION;/*jic config misc same*/
	uint16_t _len= strlen(CFG_DEVICE_FIRMWARE_VERSION);
	memcpy(_cfg->system.fwVersion, CFG_DEVICE_FIRMWARE_VERSION, _len);
	_cfg->system.fwVersion[_len]= '\0';
	_len= strlen(CFG_DEVICE_HARDWARE_VERSION);
	memcpy(_cfg->system.hwVersion, CFG_DEVICE_HARDWARE_VERSION, _len);
	_cfg->system.hwVersion[_len]= '\0';

#if PARTITION== 2
	_cfg->flash.partition= PARTITION_2_FlashPartition;
	_cfg->flash.partitionStartAddress= CFG_PARTITION_2_ADDR;
#else
	_cfg->flash.partition= PARTITION_1_FlashPartition;
	_cfg->flash.partitionStartAddress= CFG_PARTITION_1_ADDR;
#endif

	_cfg->nbiot.delayBetweenCSQ_s= 2;
	_cfg->nbiot.maximumCSQRetry= MINUTE_TO_SECONDS(15)/ _cfg->nbiot.delayBetweenCSQ_s;//MINUTE_TO_SECONDS(10)/ _cfg->nbiot.delayBetweenCSQ_s;
	_cfg->nbiot.restartDelay_ms= MINUTE_TO_MILISECONDS(1);//HOUR_TO_MILISECONDS(12);

	_cfg->nbiot.gkcoap.enabled= false;
	_cfg->nbiot.gkcoap.reportInterval_ms= HOUR_TO_MILISECONDS(1);
	_cfg->nbiot.gkcoap.packetType= 0x32;

//	_cfg->nbiot.lwm2m.enabled= true;
//	_cfg->nbiot.lwm2m.enableBootstrap= true;
//	_cfg->nbiot.lwm2m.serverPort= 5784;/*5683 5684(psk) 5783(bootstrap) 5784(bootstrap-PSK)*/
//	_cfg->nbiot.lwm2m.lifetime= 60;
//	_cfg->nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_PSK; /*BC66LINK_LWM2M_SECURITY_MODE_NONE BC66LINK_LWM2M_SECURITY_MODE_PSK*/

	memcpy(_cfg->nbiot.lwm2m.serverIP, "223.25.247.73\0", strlen("223.25.247.73")+ 1);
	//memcpy(_cfg->nbiot.lwm2m.serverIP, "113.210.22.117\0", strlen("113.210.22.117")+ 1);
	//memcpy(_cfg->nbiot.lwm2m.serverIP, "leshan.eclipseprojects.io\0", strlen("leshan.eclipseprojects.io")+ 1);
	memcpy(_cfg->nbiot.lwm2m.endpointName, "mux_urn:imei:SMK_SAMPLE_2___\0", strlen("mux_urn:imei:867997030045602")+ 1);
	_cfg->nbiot.lwm2m.enabled= true;
	_cfg->nbiot.lwm2m.enableBootstrap= false;
	_cfg->nbiot.lwm2m.serverPort= 36003;/*36002 36001 5683 5684(psk) 5783(bootstrap) 5784(bootstrap-PSK)*/
	_cfg->nbiot.lwm2m.lifetime= 3600;//3600;
	_cfg->nbiot.lwm2m.securityMode= BC66LINK_LWM2M_SECURITY_MODE_NONE; /*BC66LINK_LWM2M_SECURITY_MODE_NONE BC66LINK_LWM2M_SECURITY_MODE_PSK*/

	/*config to help stranger on quectel forum*/
//	 memcpy(_cfg->nbiot.lwm2m.endpointName, "A00001867997034736777\0",strlen("A00001867997034736777")+1);
//	 memcpy(_cfg->nbiot.lwm2m.pskId, "A00001867997034736777\0",strlen("A00001867997034736777")+1);
//	 memcpy(_cfg->nbiot.lwm2m.psk, "10203040\0",strlen("10203040")+1);

	_cfg->log.device.deviceLogEnabled= true;
	_cfg->log.device.startMarker.date= 0xFF;
	_cfg->log.device.startMarker.hour= 0xFF;
	_cfg->log.device.startMarker.minute= 0x00;
	_cfg->log.device.startMarker.second= 0x00;
	_cfg->log.device.tickType= HOUR_TickType;
	_cfg->log.device.tickSize= 1;

	_cfg->alarm.backOffPeriod_ms= 300000;

	return _status;
}

ErrorStatus CFG_LoadSystem(Config_t *_cfg)
{
	return CFG_ReadSingleStruct((uint8_t *)&(_cfg->flash), 	sizeof(Flash_t), 	CFG_PARTITION_CONFIG_ADDR);
}
