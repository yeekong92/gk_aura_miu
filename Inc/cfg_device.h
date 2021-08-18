/*
 * cfg_user.h
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahamad@georgekent.net
 */

#ifndef INC_CFG_USER_H_
#define INC_CFG_USER_H_

#define CFG_DEVICE_CONFIG_VERSION 			0x0002
#define CFG_DEVICE_FIRMWARE_VERSION			"v1.0.4"
#define CFG_DEVICE_FIRMWARE_VERSION_SHA 	"ESDTest(MagnetTriggered)"
#define CFG_DEVICE_FIRMWARE_VERSION_TECH 	"N"
#if BANK_NUMBER== 2
	#define CFG_DEVICE_BANK_NO			 	"B2"
#else
	#define CFG_DEVICE_BANK_NO			 	"B1"
#endif
#define CFG_DEVICE_HARDWARE_VERSION 		"NBIoT Version 2"

#define CFG_DEVICE_USE_RADIO_SW				0/*only for a couple of initial prototype boards that has radio switch configuration*/

#endif /* INC_CFG_USER_H_ */
