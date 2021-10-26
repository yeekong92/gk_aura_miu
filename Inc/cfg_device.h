/*
 * cfg_device.h
 *
 *  Created on: 28 Dec 2020
 *      Author: muhammad.ahamad@georgekent.net
 */

#ifndef INC_CFG_DEVICE_H_
#define INC_CFG_DEVICE_H_

//#define CFG_DEVICE_FIRMWARE_VERSION_MAJOR	"v1"
//#define CFG_DEVICE_FIRMWARE_VERSION_MINOR	"1.0"
//#define CFG_DEVICE_FIRMWARE_VERSION_TECH 	"N"
//#define CFG_DEVICE_FIRMWARE_VERSION_SHA 	"beta"
//#define CFG_DEVICE_FIRMWARE_VERSION_FULL	(	CFG_DEVICE_FIRMWARE_VERSION_MAJOR "." \
//												CFG_DEVICE_FIRMWARE_VERSION_MINOR "." \
//												CFG_DEVICE_FIRMWARE_VERSION_TECH "." \
//												CFG_DEVICE_FIRMWARE_VERSION_SHA\
//											)

#define CFG_DEVICE_FIRMWARE_VERSION		    FIRMWARE_VERSION

#if PARTITION== 2
	#define CFG_DEVICE_BANK_NO			 	"P2"
#else
	#define CFG_DEVICE_BANK_NO			 	"P1"
#endif
#define CFG_DEVICE_HARDWARE_VERSION 		"NBIoT Version 2"

#define CFG_DEVICE_USE_RADIO_SW				0/*only for a couple of initial prototype boards that has radio switch configuration*/

#endif /* INC_CFG_DEVICE_H_ */
