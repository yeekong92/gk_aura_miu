/*
 * lis2dh12.h
 *
 *  Created on: 18 Jan 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef SENSOR_LIS2DH12_H_
#define SENSOR_LIS2DH12_H_

#include "main.h"

#define LIS2DH12_CFG_I2C_TIMEOUT_MAX    0x2000

#define LIS2DH12_CFG_I2C_ADDRESS_LOW    0x30  // SAD[0] = 0
#define LIS2DH12_CFG_I2C_ADDRESS_HIGH   0x32  // SAD[0] = 1
#define LIS2DH12_CFG_I2C_ADDRESS 		LIS2DH12_CFG_I2C_ADDRESS_HIGH

#define LIS2DH12_CFG_6D_THRESHOLD			0x36//0x3E/*80 degree*//*region of which 6D interrupt is generated*/
#define LIS2DH12_CFG_6D_THRESHOLD_CLEARANCE	0x1F/*30 degree*//*clearance from threshold of which 6d interrupt of the axis need to be disabled*/

typedef enum
{
	LIS2DH12_MODE_CUSTOM= 0,
	LIS2DH12_MODE_6D_EXTENDED= 1,
}LIS2DH12_Mode_Typedef;

typedef enum
{
	LIS2DH12_INT1= 0,
	LIS2DH12_INT2= 1

}LIS2DH12_INT_Typedef;

#endif /* SENSOR_LIS2DH12_H_ */
